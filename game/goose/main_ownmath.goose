import std;
import os;

extern fn plat_init(grid: i32, title: const u8&) -> i32;
extern fn plat_pump() -> i32;
extern fn plat_client_width() -> i32;
extern fn plat_client_height() -> i32;
extern fn plat_upload(first_float: const f32&, byte_count: i32);
extern fn plat_draw(instance_count: i32, capture: i32);
extern fn plat_swap();
extern fn plat_last_gpu_ns() -> i64;
extern fn plat_samples() -> i64;
extern fn plat_pixel_r() -> i32;
extern fn plat_pixel_g() -> i32;
extern fn plat_pixel_b() -> i32;
extern fn plat_gl_error() -> i32;
extern fn plat_now() -> f64;
extern fn plat_process_cpu() -> f64;
extern fn plat_shutdown();
extern fn plat_print_ready(grid: i32, count: i32);
extern fn plat_print_check(tag: const u8&, m: const f32&);
extern fn plat_print_bench(grid: i32, count: i32, width: i32, height: i32, frames: i32, wall: f64, fps: f64, cpu_update_ms: f64, cpu_frame_ms: f64, gpu_ms: f64, cpu_process_pct: f64, samples: i64, pr: i32, pg: i32, pb: i32, gl_error: i32);

struct Mat { c: f32[16] }
struct Base { x: f32, y: f32, z: f32, spin: f32, phase: f32 }
struct OwnRed { r: f32, q: i32 }

let SCALE: f32 = 0.45;
let SPACING: f32 = 1.25;
let WARMUP = 2.0;

var mats: Mat[>..] = [];
var bases: Base[>..] = [];
type Ix = u64 in mats;

// Same Cephes f32 steps (Stephen L. Moshier) as the C++ OWN_MATH fill and the Rust ownmath feature.
// Cody-Waite reduction by pi/4, then the minimax. Four calls per cube stay.
checkfree fn own_reduce(x: f32) -> OwnRed {
    let ax: f32 = if x < 0.0 { -x } else { x };
    let y: f32 = ax * 0x1.45f306p0;
    let j0: i32 = y as! i32;
    let mask: i32 = ~1;
    let j: i32 = (j0 + 1) & mask;
    let yf: f32 = j;
    let r: f32 = ((ax - yf * 0x1.920000p-1) - yf * 0x1.fb4000p-13) - yf * 0x1.4442d2p-25;
    return OwnRed { r: r, q: j };
}

checkfree fn own_eval(rr: f32, q: i32) -> f32 {
    let z: f32 = rr * rr;
    let s: f32 = rr + (rr * z) * (-0x1.555546p-3 + z * (0x1.11073cp-7 + z * -0x1.9943f2p-13));
    let c: f32 = 1.0 + z * (-0.5 + z * (0x1.55554ap-5 + z * (-0x1.6c0c34p-10 + z * 0x1.99eb9cp-16)));
    var y: f32 = if (q & 2) == 0 { s } else { c };
    if (q & 4) != 0 { y = -y; }
    return y;
}

checkfree fn own_sin(x: f32) -> f32 {
    let red = own_reduce(x);
    let y: f32 = own_eval(red.r, red.q);
    if x < 0.0 { return -y; }
    return y;
}

checkfree fn own_cos(x: f32) -> f32 {
    let red = own_reduce(x);
    return own_eval(red.r, red.q + 2);
}

fn allocate(count: i64, grid: i64) {
    let origin: f32 = (grid - 1) as f32 * 0.5;
    let area = grid * grid;
    var blank: f32[16] = [0.0; 16];
    let zm = Mat { c: blank };
    for i in count {
        let x = i % grid;
        let y = (i / grid) % grid;
        let z = i / area;
        bases.push(Base {
            x: (x as f32 - origin) * SPACING,
            y: (y as f32 - origin) * SPACING,
            z: (z as f32 - origin) * SPACING,
            spin: 0.6 + (i % 97) as f32 * 0.015,
            phase: (i % 1024) as f32 * 0.01
        });
        mats.push(zm);
    }
}

// Hot loop: one column-major Ry*Rx*scale plus translation per cube.
checkfree fn fill_mats(time: f32) {
    assert(bases.len >= mats.len);
    for i in mats.len {
        let id = i as Ix;
        let ay: f32 = time * bases[id].spin + bases[id].phase;
        let ax: f32 = ay * 0.73;
        let cy: f32 = own_cos(ay);
        let sy: f32 = own_sin(ay);
        let cx: f32 = own_cos(ax);
        let sx: f32 = own_sin(ax);
        let x: f32 = bases[id].x;
        let y: f32 = bases[id].y;
        let z: f32 = bases[id].z;
        mats[id].c[0] = cy * SCALE;
        mats[id].c[1] = 0.0;
        mats[id].c[2] = -sy * SCALE;
        mats[id].c[3] = 0.0;
        mats[id].c[4] = sy * sx * SCALE;
        mats[id].c[5] = cx * SCALE;
        mats[id].c[6] = cy * sx * SCALE;
        mats[id].c[7] = 0.0;
        mats[id].c[8] = sy * cx * SCALE;
        mats[id].c[9] = -sx * SCALE;
        mats[id].c[10] = cy * cx * SCALE;
        mats[id].c[11] = 0.0;
        mats[id].c[12] = x;
        mats[id].c[13] = y;
        mats[id].c[14] = z;
        mats[id].c[15] = 1.0;
    }
}

fn main() {
    var grid: i64 = 64;
    var measure_sec = 10.0;
    if arg_count() >= 2 {
        var a1: u8[>..] = [];
        arg(1, a1);
        let v, ok = parse_int(a1);
        if ok { grid = v; } else { grid = 0; }
    }
    if arg_count() >= 3 {
        var a2: u8[>..] = [];
        arg(2, a2);
        let v, ok = parse_flt(a2);
        if ok { measure_sec = v; } else { measure_sec = 0.0; }
    }
    if grid < 1 { grid = 1; }
    if grid > 128 { grid = 128; }
    if measure_sec < 0.5 { measure_sec = 0.5; }

    let count = grid * grid * grid;
    allocate(count, grid);

    let title = "3D bench goose own\0";
    if plat_init(grid as i32, title[0]) == 0 { exit(1); }

    fill_mats(1.0);
    let tag0 = "i0\0";
    plat_print_check(tag0[0], mats[0].c[0]);
    if count > 1 {
        let tag1 = "i1\0";
        plat_print_check(tag1[0], mats[1].c[0]);
    }
    plat_print_ready(grid as i32, count as i32);

    let t_start = plat_now();
    var measuring = false;
    var measure_t0 = 0.0;
    var cpu_t0 = 0.0;
    var gpu_sum = 0.0;
    var gpu_n = 0;
    var update_sum = 0.0;
    var frame_sum = 0.0;
    var frames = 0;
    var sample_read = false;

    while true {
        if plat_pump() == 0 { break; }
        let now = plat_now();
        let elapsed = now - t_start;
        if !measuring && elapsed >= WARMUP {
            measuring = true;
            measure_t0 = plat_now();
            cpu_t0 = plat_process_cpu();
            gpu_sum = 0.0;
            gpu_n = 0;
            update_sum = 0.0;
            frame_sum = 0.0;
            frames = 0;
        }
        if measuring && plat_now() - measure_t0 >= measure_sec { break; }

        let frame_t0 = plat_now();
        let record = measuring;
        let sim_t: f32 = (now - t_start) as f32;

        let up0 = plat_now();
        fill_mats(sim_t);
        plat_upload(mats[0].c[0], (count * 64) as i32);
        let up1 = plat_now();

        let capture: i32 = if !sample_read && elapsed > 0.35 { 1 } else { 0 };
        if capture == 1 { sample_read = true; }
        plat_draw(count as i32, capture);
        plat_swap();

        let gpu_ns = plat_last_gpu_ns();
        if record && gpu_ns >= 0 {
            gpu_sum += gpu_ns * 1e-6;
            gpu_n += 1;
        }

        let frame_t1 = plat_now();
        if record {
            update_sum += (up1 - up0) * 1e3;
            frame_sum += (frame_t1 - frame_t0) * 1e3;
            frames += 1;
        }
    }

    let wall = plat_now() - measure_t0;
    let cpu = plat_process_cpu() - cpu_t0;
    let fps = if frames > 0 && wall > 0.0 { frames / wall } else { 0.0 };
    let cpu_pct = if wall > 0.0 { cpu / wall * 100.0 } else { 0.0 };
    let upd = if frames > 0 { update_sum / frames } else { 0.0 };
    let frm = if frames > 0 { frame_sum / frames } else { 0.0 };
    let gpu = if gpu_n > 0 { gpu_sum / gpu_n } else { 0.0 };
    plat_print_bench(grid as i32, count as i32, plat_client_width(), plat_client_height(), frames as i32, wall, fps, upd, frm, gpu, cpu_pct, plat_samples(), plat_pixel_r(), plat_pixel_g(), plat_pixel_b(), plat_gl_error());
    plat_shutdown();
    if frames > 0 { exit(0); }
    exit(1);
}
