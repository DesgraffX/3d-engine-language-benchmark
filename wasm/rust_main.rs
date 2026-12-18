// WASM port of the Rust cube bench. The fill matches src/main.rs and calls
// the same C sinf/cosf. WebGL lives in platform_wasm.c.

use std::alloc::{alloc, dealloc, Layout};
use std::process::exit;

const SPACING: f32 = 1.25;
const SCALE: f32 = 0.45;
const WARMUP: f64 = 2.0;

#[repr(C)]
#[derive(Clone, Copy)]
struct Base {
    x: f32,
    y: f32,
    z: f32,
    spin: f32,
    phase: f32,
}

extern "C" {
    fn sinf(x: f32) -> f32;
    fn cosf(x: f32) -> f32;
    fn plat_init(grid: i32, title: *const i8) -> i32;
    fn plat_pump() -> i32;
    fn plat_client_width() -> i32;
    fn plat_client_height() -> i32;
    fn plat_upload(first_float: *const f32, byte_count: i32);
    fn plat_draw(instance_count: i32, capture: i32);
    fn plat_swap();
    fn plat_last_gpu_ns() -> i64;
    fn plat_samples() -> i64;
    fn plat_pixel_r() -> i32;
    fn plat_pixel_g() -> i32;
    fn plat_pixel_b() -> i32;
    fn plat_gl_error() -> i32;
    fn plat_now() -> f64;
    fn plat_process_cpu() -> f64;
    fn plat_shutdown();
    fn plat_print_check(tag: *const i8, m: *const f32);
}

#[inline(always)]
fn fill_mats(mats: *mut f32, base: *const Base, count: i32, time: f32) {
    let n = count as usize;
    for i in 0..n {
        unsafe {
            let b = &*base.add(i);
            let ay = time * b.spin + b.phase;
            let ax = ay * 0.73f32;
            let cy = cosf(ay);
            let sy = sinf(ay);
            let cx = cosf(ax);
            let sx = sinf(ax);
            let m = mats.add(i << 4);
            *m.add(0) = cy * SCALE;
            *m.add(1) = 0.0;
            *m.add(2) = -sy * SCALE;
            *m.add(3) = 0.0;
            *m.add(4) = sy * sx * SCALE;
            *m.add(5) = cx * SCALE;
            *m.add(6) = cy * sx * SCALE;
            *m.add(7) = 0.0;
            *m.add(8) = sy * cx * SCALE;
            *m.add(9) = -sx * SCALE;
            *m.add(10) = cy * cx * SCALE;
            *m.add(11) = 0.0;
            *m.add(12) = b.x;
            *m.add(13) = b.y;
            *m.add(14) = b.z;
            *m.add(15) = 1.0;
        }
    }
}

fn alloc_bytes(bytes: usize) -> *mut u8 {
    let align = 64;
    let n = (bytes + align - 1) & !(align - 1);
    let layout = Layout::from_size_align(n, align).unwrap();
    let p = unsafe { alloc(layout) };
    if p.is_null() {
        eprintln!("error: alloc");
        exit(1);
    }
    p
}

fn main() {
    let mut grid: i32 = 64;
    let mut measure_sec = 10.0f64;
    let args: Vec<String> = std::env::args().skip(1).collect();
    if !args.is_empty() {
        grid = args[0].parse().unwrap_or(0);
    }
    if args.len() >= 2 {
        measure_sec = args[1].parse().unwrap_or(0.0);
    }
    if grid < 1 {
        grid = 1;
    }
    if grid > 128 {
        grid = 128;
    }
    if measure_sec < 0.5 {
        measure_sec = 0.5;
    }
    let count = grid * grid * grid;
    let title = c"3D bench rust wasm";
    if unsafe { plat_init(grid, title.as_ptr()) } == 0 {
        exit(1);
    }

    let base = alloc_bytes(std::mem::size_of::<Base>() * count as usize) as *mut Base;
    let mats = alloc_bytes(4 * 16 * count as usize) as *mut f32;
    let origin = (grid as f32 - 1.0) * 0.5;
    for i in 0..count {
        let x = i % grid;
        let y = (i / grid) % grid;
        let z = i / (grid * grid);
        unsafe {
            let b = &mut *base.add(i as usize);
            b.x = (x as f32 - origin) * SPACING;
            b.y = (y as f32 - origin) * SPACING;
            b.z = (z as f32 - origin) * SPACING;
            b.spin = 0.6 + (i % 97) as f32 * 0.015;
            b.phase = (i % 1024) as f32 * 0.01;
        }
    }

    fill_mats(mats, base, count, 1.0);
    let tag0 = c"i0";
    unsafe { plat_print_check(tag0.as_ptr(), mats) };
    if count > 1 {
        let tag1 = c"i1";
        unsafe { plat_print_check(tag1.as_ptr(), mats.add(16)) };
    }
    println!("READY lang=rust grid={grid} count={count}");

    let t_start = unsafe { plat_now() };
    let mut measuring = false;
    let mut measure_t0 = 0.0;
    let mut cpu_t0 = 0.0;
    let mut gpu_sum = 0.0;
    let mut gpu_n = 0i32;
    let mut update_sum = 0.0;
    let mut frame_sum = 0.0;
    let mut frames = 0i32;
    let mut sample_read = false;

    while unsafe { plat_pump() } != 0 {
        let now = unsafe { plat_now() };
        let elapsed = now - t_start;
        if !measuring && elapsed >= WARMUP {
            measuring = true;
            measure_t0 = unsafe { plat_now() };
            cpu_t0 = unsafe { plat_process_cpu() };
            gpu_sum = 0.0;
            gpu_n = 0;
            update_sum = 0.0;
            frame_sum = 0.0;
            frames = 0;
        }
        if measuring && unsafe { plat_now() } - measure_t0 >= measure_sec {
            break;
        }
        let frame_t0 = unsafe { plat_now() };
        let record = measuring;
        let sim_t = (now - t_start) as f32;
        let up0 = unsafe { plat_now() };
        fill_mats(mats, base, count, sim_t);
        unsafe { plat_upload(mats, count * 64) };
        let up1 = unsafe { plat_now() };
        let capture = if !sample_read && elapsed > 0.35 { 1 } else { 0 };
        if capture == 1 {
            sample_read = true;
        }
        unsafe {
            plat_draw(count, capture);
            plat_swap();
        }
        let gpu_ns = unsafe { plat_last_gpu_ns() };
        if record && gpu_ns >= 0 {
            gpu_sum += gpu_ns as f64 * 1e-6;
            gpu_n += 1;
        }
        let frame_t1 = unsafe { plat_now() };
        if record {
            update_sum += (up1 - up0) * 1e3;
            frame_sum += (frame_t1 - frame_t0) * 1e3;
            frames += 1;
        }
    }

    let wall = unsafe { plat_now() } - measure_t0;
    let cpu = unsafe { plat_process_cpu() } - cpu_t0;
    let fps = if frames > 0 && wall > 0.0 {
        frames as f64 / wall
    } else {
        0.0
    };
    let cpu_pct = if wall > 0.0 { cpu / wall * 100.0 } else { 0.0 };
    let upd = if frames > 0 { update_sum / frames as f64 } else { 0.0 };
    let frm = if frames > 0 { frame_sum / frames as f64 } else { 0.0 };
    let gpu = if gpu_n > 0 { gpu_sum / gpu_n as f64 } else { 0.0 };
    let width = unsafe { plat_client_width() };
    let height = unsafe { plat_client_height() };
    let samples = unsafe { plat_samples() };
    let pr = unsafe { plat_pixel_r() };
    let pg = unsafe { plat_pixel_g() };
    let pb = unsafe { plat_pixel_b() };
    let gl_error = unsafe { plat_gl_error() };
    println!(
        "BENCH lang=rust grid={grid} count={count} width={width} height={height} frames={frames} wall_s={wall:.6} fps={fps:.2} cpu_update_ms={upd:.4} cpu_frame_ms={frm:.4} gpu_ms={gpu:.4} cpu_process_pct={cpu_pct:.2} samples={samples} pixel={pr},{pg},{pb} gl_error={gl_error}"
    );
    unsafe {
        dealloc(
            base as *mut u8,
            Layout::from_size_align((std::mem::size_of::<Base>() * count as usize + 63) & !63, 64)
                .unwrap(),
        );
        dealloc(
            mats as *mut u8,
            Layout::from_size_align((4 * 16 * count as usize + 63) & !63, 64).unwrap(),
        );
        plat_shutdown();
    }
    exit(if frames > 0 { 0 } else { 1 });
}
