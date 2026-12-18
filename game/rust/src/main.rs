// Spinning-cube OpenGL stress. Same scene as the C++ repo.
// Default angles go through ucrt sinf/cosf so CHECK matches MSVC std::sin(float).
// `ownmath` replaces those four calls with the Cephes f32 polynomial in main.cpp.

use std::ffi::{CStr, CString};
use std::process::exit;
use std::ptr;
use std::sync::atomic::{AtomicBool, AtomicU64, Ordering};

use windows::core::{w, PCSTR, PCWSTR};
use windows::Win32::Foundation::{FILETIME, HINSTANCE, HWND, LPARAM, LRESULT, RECT, WPARAM};
use windows::Win32::Graphics::Gdi::{GetDC, ReleaseDC, HDC};
use windows::Win32::Graphics::OpenGL::{
    glClear, glClearColor, glCullFace, glDepthFunc, glEnable, glFinish, glFrontFace, glGetError,
    glReadPixels, glViewport, ChoosePixelFormat, SetPixelFormat, SwapBuffers, HGLRC,
    PFD_DOUBLEBUFFER, PFD_DRAW_TO_WINDOW, PFD_SUPPORT_OPENGL, PFD_TYPE_RGBA, PIXELFORMATDESCRIPTOR,
    wglCreateContext, wglDeleteContext, wglGetProcAddress, wglMakeCurrent,
};
use windows::Win32::System::Console::{
    GetConsoleMode, GetStdHandle, SetConsoleMode, CONSOLE_MODE, ENABLE_EXTENDED_FLAGS,
    ENABLE_QUICK_EDIT_MODE, STD_INPUT_HANDLE,
};
use windows::Win32::System::LibraryLoader::{GetModuleHandleW, GetProcAddress};
use windows::Win32::System::Performance::{QueryPerformanceCounter, QueryPerformanceFrequency};
use windows::Win32::System::Threading::{GetCurrentProcess, GetProcessTimes};
use windows::Win32::UI::Input::KeyboardAndMouse::VK_ESCAPE;
use windows::Win32::UI::WindowsAndMessaging::{
    AdjustWindowRect, CreateWindowExW, DefWindowProcW, DestroyWindow, DispatchMessageW,
    GetClientRect, LoadCursorW, PeekMessageW, PostQuitMessage, RegisterClassW, TranslateMessage,
    CS_OWNDC, CW_USEDEFAULT, HCURSOR, IDC_ARROW, MSG, PM_REMOVE, WINDOW_EX_STYLE, WNDCLASSW,
    WS_OVERLAPPEDWINDOW, WS_VISIBLE, WM_CLOSE, WM_DESTROY, WM_KEYDOWN, WM_QUIT,
};

const WIDTH: i32 = 1280;
const HEIGHT: i32 = 720;
const SPACING: f32 = 1.25;
const SCALE: f32 = 0.45;
const WARMUP: f64 = 2.0;
const DEFAULT_GRID: i32 = 64;

const GL_DEPTH_TEST: u32 = 0x0B71;
const GL_LESS: u32 = 0x0201;
const GL_CULL_FACE: u32 = 0x0B44;
const GL_BACK: u32 = 0x0405;
const GL_CCW: u32 = 0x0901;
const GL_COLOR_BUFFER_BIT: u32 = 0x0000_4000;
const GL_DEPTH_BUFFER_BIT: u32 = 0x0000_0100;
const GL_TRIANGLES: u32 = 0x0004;
const GL_FLOAT: u32 = 0x1406;
const GL_UNSIGNED_BYTE: u32 = 0x1401;
const GL_RGBA: u32 = 0x1908;
const GL_ARRAY_BUFFER: u32 = 0x8892;
const GL_STATIC_DRAW: u32 = 0x88E4;
const GL_STREAM_DRAW: u32 = 0x88E0;
const GL_TIME_ELAPSED: u32 = 0x88BF;
const GL_SAMPLES_PASSED: u32 = 0x8914;
const GL_QUERY_RESULT: u32 = 0x8866;
const GL_FRAGMENT_SHADER: u32 = 0x8B30;
const GL_VERTEX_SHADER: u32 = 0x8B31;
const GL_COMPILE_STATUS: u32 = 0x8B81;
const GL_LINK_STATUS: u32 = 0x8B82;

const WGL_CONTEXT_MAJOR_VERSION_ARB: i32 = 0x2091;
const WGL_CONTEXT_MINOR_VERSION_ARB: i32 = 0x2092;
const WGL_CONTEXT_PROFILE_MASK_ARB: i32 = 0x9126;
const WGL_CONTEXT_CORE_PROFILE_BIT_ARB: i32 = 0x0000_0001;

const VS_SRC: &str = "\
#version 450 core
layout(location = 0) in vec3 a_pos;
layout(location = 1) in vec3 a_nrm;
layout(location = 2) in mat4 i_model;
uniform mat4 u_vp;
out vec3 v_nrm;
void main() {
    vec4 world = i_model * vec4(a_pos, 1.0);
    v_nrm = mat3(i_model) * a_nrm;
    gl_Position = u_vp * world;
}
";

const FS_SRC: &str = "\
#version 450 core
in vec3 v_nrm;
out vec4 o_color;
void main() {
    vec3 n = normalize(v_nrm);
    vec3 l = normalize(vec3(0.35, 0.85, 0.40));
    float ndl = max(dot(n, l), 0.12);
    vec3 base = vec3(0.82, 0.36, 0.14);
    o_color = vec4(base * ndl, 1.0);
}
";

extern "C" {
    #[cfg(not(feature = "ownmath"))]
    fn sinf(x: f32) -> f32;
    #[cfg(not(feature = "ownmath"))]
    fn cosf(x: f32) -> f32;
    fn sqrtf(x: f32) -> f32;
    fn tanf(x: f32) -> f32;
    fn fflush(file: *mut core::ffi::c_void) -> i32;
    fn __acrt_iob_func(fd: u32) -> *mut core::ffi::c_void;
    fn atoi(s: *const i8) -> i32;
    fn atof(s: *const i8) -> f64;
}

// UCRT implements printf as a header inline. This import lib provides the symbol.
#[link(name = "legacy_stdio_definitions")]
extern "C" {
    fn printf(fmt: *const i8, ...) -> i32;
}

// Same Cephes f32 steps (Stephen L. Moshier) as OWN_MATH in the C++ fill and main_ownmath.goose.
// from_bits holds those f32 values. This rustc rejects hexadecimal float literals.
#[cfg(feature = "ownmath")]
fn own_reduce(x: f32) -> (f32, i32) {
    let ax = if x < 0.0 { -x } else { x };
    let y = ax * f32::from_bits(0x3fa2_f983);
    let j0 = y as i32;
    let j = (j0 + 1) & !1i32;
    let yf = j as f32;
    let r = ((ax - yf * f32::from_bits(0x3f49_0000)) - yf * f32::from_bits(0x397d_a000))
        - yf * f32::from_bits(0x3322_2169);
    (r, j)
}

#[cfg(feature = "ownmath")]
fn own_eval(rr: f32, q: i32) -> f32 {
    let z = rr * rr;
    let s = rr
        + (rr * z)
            * (f32::from_bits(0xbe2a_aaa3)
                + z * (f32::from_bits(0x3c08_839e) + z * f32::from_bits(0xb94c_a1f9)));
    let c = 1.0f32
        + z * (-0.5f32
            + z * (f32::from_bits(0x3d2a_aaa5)
                + z * (f32::from_bits(0xbab6_061a) + z * f32::from_bits(0x37cc_f5ce))));
    let mut y = if (q & 2) == 0 { s } else { c };
    if (q & 4) != 0 {
        y = -y;
    }
    y
}

#[cfg(feature = "ownmath")]
fn own_sin(x: f32) -> f32 {
    let (r, q) = own_reduce(x);
    let y = own_eval(r, q);
    if x < 0.0 { -y } else { y }
}

#[cfg(feature = "ownmath")]
fn own_cos(x: f32) -> f32 {
    let (r, q) = own_reduce(x);
    own_eval(r, q + 2)
}

static QUIT: AtomicBool = AtomicBool::new(false);

#[repr(C)]
#[derive(Clone, Copy)]
struct Base {
    x: f32,
    y: f32,
    z: f32,
    spin: f32,
    phase: f32,
}

const _: () = assert!(std::mem::size_of::<Base>() == 20);

struct Aligned<T> {
    ptr: ptr::NonNull<T>,
    len: usize,
    layout: std::alloc::Layout,
}

impl<T> Aligned<T> {
    fn new_zeroed(len: usize) -> Self {
        let layout = std::alloc::Layout::array::<T>(len)
            .unwrap()
            .align_to(64)
            .unwrap_or_else(|_| die("alloc"));
        let raw = unsafe { std::alloc::alloc_zeroed(layout) };
        let Some(ptr) = ptr::NonNull::new(raw as *mut T) else {
            die("alloc");
        };
        Self { ptr, len, layout }
    }

    fn as_slice(&self) -> &[T] {
        unsafe { std::slice::from_raw_parts(self.ptr.as_ptr(), self.len) }
    }

    fn as_mut_slice(&mut self) -> &mut [T] {
        unsafe { std::slice::from_raw_parts_mut(self.ptr.as_ptr(), self.len) }
    }
}

impl<T> Drop for Aligned<T> {
    fn drop(&mut self) {
        unsafe { std::alloc::dealloc(self.ptr.as_ptr() as *mut u8, self.layout) }
    }
}

#[derive(Clone, Copy)]
struct Gl {
    create_shader: unsafe extern "system" fn(u32) -> u32,
    shader_source: unsafe extern "system" fn(u32, i32, *const *const i8, *const i32),
    compile_shader: unsafe extern "system" fn(u32),
    get_shader_iv: unsafe extern "system" fn(u32, u32, *mut i32),
    get_shader_info_log: unsafe extern "system" fn(u32, i32, *mut i32, *mut i8),
    delete_shader: unsafe extern "system" fn(u32),
    create_program: unsafe extern "system" fn() -> u32,
    attach_shader: unsafe extern "system" fn(u32, u32),
    link_program: unsafe extern "system" fn(u32),
    get_program_iv: unsafe extern "system" fn(u32, u32, *mut i32),
    get_program_info_log: unsafe extern "system" fn(u32, i32, *mut i32, *mut i8),
    use_program: unsafe extern "system" fn(u32),
    get_uniform_location: unsafe extern "system" fn(u32, *const i8) -> i32,
    uniform_matrix4fv: unsafe extern "system" fn(i32, i32, u8, *const f32),
    gen_vertex_arrays: unsafe extern "system" fn(i32, *mut u32),
    bind_vertex_array: unsafe extern "system" fn(u32),
    gen_buffers: unsafe extern "system" fn(i32, *mut u32),
    bind_buffer: unsafe extern "system" fn(u32, u32),
    buffer_data: unsafe extern "system" fn(u32, isize, *const core::ffi::c_void, u32),
    buffer_sub_data: unsafe extern "system" fn(u32, isize, isize, *const core::ffi::c_void),
    enable_vertex_attrib_array: unsafe extern "system" fn(u32),
    vertex_attrib_pointer: unsafe extern "system" fn(u32, i32, u32, u8, i32, *const core::ffi::c_void),
    vertex_attrib_divisor: unsafe extern "system" fn(u32, u32),
    draw_arrays_instanced: unsafe extern "system" fn(u32, i32, i32, i32),
    gen_queries: unsafe extern "system" fn(i32, *mut u32),
    begin_query: unsafe extern "system" fn(u32, u32),
    end_query: unsafe extern "system" fn(u32),
    get_query_object_ui64v: unsafe extern "system" fn(u32, u32, *mut u64),
    create_context_attribs: unsafe extern "system" fn(HDC, HGLRC, *const i32) -> HGLRC,
    swap_interval: unsafe extern "system" fn(i32) -> i32,
}

fn die(msg: &str) -> ! {
    eprintln!("error: {msg}");
    exit(1);
}

fn flush_stdout() {
    unsafe { fflush(__acrt_iob_func(1)); }
}

fn proc_addr(p: Option<unsafe extern "system" fn() -> isize>) -> isize {
    p.map(|f| f as usize as isize).unwrap_or(0)
}

fn load_gl(name: &str) -> *const core::ffi::c_void {
    let c = CString::new(name).unwrap_or_else(|_| die("gl name"));
    let pc = PCSTR::from_raw(c.as_ptr() as *const u8);
    unsafe {
        let addr = proc_addr(wglGetProcAddress(pc));
        if addr == 0 || addr == 1 || addr == 2 || addr == 3 || addr == -1 {
            let lib = GetModuleHandleW(w!("opengl32.dll")).unwrap_or_else(|_| die("opengl32"));
            let addr2 = proc_addr(GetProcAddress(lib, pc));
            if addr2 == 0 {
                eprintln!("error: missing GL entry {name}");
                exit(1);
            }
            return addr2 as *const core::ffi::c_void;
        }
        addr as *const core::ffi::c_void
    }
}

fn load_fn<T: Copy>(name: &str) -> T {
    let p = load_gl(name);
    assert_eq!(std::mem::size_of::<T>(), std::mem::size_of::<*const ()>());
    unsafe { std::mem::transmute_copy(&p) }
}

fn load_gl_funcs() -> Gl {
    Gl {
        create_shader: load_fn("glCreateShader"),
        shader_source: load_fn("glShaderSource"),
        compile_shader: load_fn("glCompileShader"),
        get_shader_iv: load_fn("glGetShaderiv"),
        get_shader_info_log: load_fn("glGetShaderInfoLog"),
        delete_shader: load_fn("glDeleteShader"),
        create_program: load_fn("glCreateProgram"),
        attach_shader: load_fn("glAttachShader"),
        link_program: load_fn("glLinkProgram"),
        get_program_iv: load_fn("glGetProgramiv"),
        get_program_info_log: load_fn("glGetProgramInfoLog"),
        use_program: load_fn("glUseProgram"),
        get_uniform_location: load_fn("glGetUniformLocation"),
        uniform_matrix4fv: load_fn("glUniformMatrix4fv"),
        gen_vertex_arrays: load_fn("glGenVertexArrays"),
        bind_vertex_array: load_fn("glBindVertexArray"),
        gen_buffers: load_fn("glGenBuffers"),
        bind_buffer: load_fn("glBindBuffer"),
        buffer_data: load_fn("glBufferData"),
        buffer_sub_data: load_fn("glBufferSubData"),
        enable_vertex_attrib_array: load_fn("glEnableVertexAttribArray"),
        vertex_attrib_pointer: load_fn("glVertexAttribPointer"),
        vertex_attrib_divisor: load_fn("glVertexAttribDivisor"),
        draw_arrays_instanced: load_fn("glDrawArraysInstanced"),
        gen_queries: load_fn("glGenQueries"),
        begin_query: load_fn("glBeginQuery"),
        end_query: load_fn("glEndQuery"),
        get_query_object_ui64v: load_fn("glGetQueryObjectui64v"),
        create_context_attribs: load_fn("wglCreateContextAttribsARB"),
        swap_interval: load_fn("wglSwapIntervalEXT"),
    }
}

fn create_context(dc: HDC) -> (HGLRC, Gl) {
    unsafe {
        let pfd = PIXELFORMATDESCRIPTOR {
            nSize: std::mem::size_of::<PIXELFORMATDESCRIPTOR>() as u16,
            nVersion: 1,
            dwFlags: PFD_DRAW_TO_WINDOW | PFD_SUPPORT_OPENGL | PFD_DOUBLEBUFFER,
            iPixelType: PFD_TYPE_RGBA,
            cColorBits: 32,
            cDepthBits: 24,
            cStencilBits: 8,
            iLayerType: 0,
            ..Default::default()
        };
        let fmt = ChoosePixelFormat(dc, &pfd);
        if fmt == 0 || SetPixelFormat(dc, fmt, &pfd).is_err() {
            die("SetPixelFormat");
        }
        let legacy = wglCreateContext(dc).unwrap_or_else(|_| die("legacy context"));
        if wglMakeCurrent(dc, legacy).is_err() {
            die("legacy context");
        }
        let gl = load_gl_funcs();
        let attrs = [
            WGL_CONTEXT_MAJOR_VERSION_ARB,
            4,
            WGL_CONTEXT_MINOR_VERSION_ARB,
            5,
            WGL_CONTEXT_PROFILE_MASK_ARB,
            WGL_CONTEXT_CORE_PROFILE_BIT_ARB,
            0,
        ];
        let core = (gl.create_context_attribs)(dc, HGLRC(ptr::null_mut()), attrs.as_ptr());
        let _ = wglMakeCurrent(HDC(ptr::null_mut()), HGLRC(ptr::null_mut()));
        let _ = wglDeleteContext(legacy);
        if core.is_invalid() || wglMakeCurrent(dc, core).is_err() {
            die("OpenGL 4.5 context");
        }
        (gl.swap_interval)(0);
        (core, gl)
    }
}

fn shader_log(get: unsafe extern "system" fn(u32, i32, *mut i32, *mut i8), obj: u32) -> String {
    let mut log = [0i8; 2048];
    unsafe { get(obj, log.len() as i32, ptr::null_mut(), log.as_mut_ptr()) };
    unsafe { CStr::from_ptr(log.as_ptr()) }.to_string_lossy().into_owned()
}

fn compile_shader(gl: &Gl, kind: u32, src: &str) -> u32 {
    let c = CString::new(src).unwrap_or_else(|_| die("shader"));
    unsafe {
        let sh = (gl.create_shader)(kind);
        let p = c.as_ptr();
        (gl.shader_source)(sh, 1, &p, ptr::null());
        (gl.compile_shader)(sh);
        let mut ok = 0i32;
        (gl.get_shader_iv)(sh, GL_COMPILE_STATUS, &mut ok);
        if ok == 0 {
            eprintln!("shader: {}", shader_log(gl.get_shader_info_log, sh));
            die("shader compile");
        }
        sh
    }
}

#[inline(always)]
fn fill_mats(mats: &mut [f32], base: &[Base], count: i32, time: f32) {
    let n = count as usize;
    let mp = mats.as_mut_ptr();
    let bp = base.as_ptr();
    for i in 0..n {
        unsafe {
            let b = &*bp.add(i);
            let ay = time * b.spin + b.phase;
            let ax = ay * 0.73f32;
            #[cfg(feature = "ownmath")]
            let cy = own_cos(ay);
            #[cfg(feature = "ownmath")]
            let sy = own_sin(ay);
            #[cfg(feature = "ownmath")]
            let cx = own_cos(ax);
            #[cfg(feature = "ownmath")]
            let sx = own_sin(ax);
            #[cfg(not(feature = "ownmath"))]
            let cy = cosf(ay);
            #[cfg(not(feature = "ownmath"))]
            let sy = sinf(ay);
            #[cfg(not(feature = "ownmath"))]
            let cx = cosf(ax);
            #[cfg(not(feature = "ownmath"))]
            let sx = sinf(ax);
            let m = mp.add(i << 4);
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

fn push_face(
    v: &mut [f32],
    n: &mut usize,
    nx: f32,
    ny: f32,
    nz: f32,
    c0: (f32, f32, f32),
    c1: (f32, f32, f32),
    c2: (f32, f32, f32),
    c3: (f32, f32, f32),
) {
    let p = [c0, c1, c2, c3];
    const IDX: [usize; 6] = [0, 1, 2, 0, 2, 3];
    for &k in &IDX {
        let c = p[k];
        v[*n] = c.0;
        *n += 1;
        v[*n] = c.1;
        *n += 1;
        v[*n] = c.2;
        *n += 1;
        v[*n] = nx;
        *n += 1;
        v[*n] = ny;
        *n += 1;
        v[*n] = nz;
        *n += 1;
    }
}

fn look_at(m: &mut [f32; 16], ex: f32, ey: f32, ez: f32, tx: f32, ty: f32, tz: f32) {
    let mut fx = tx - ex;
    let mut fy = ty - ey;
    let mut fz = tz - ez;
    let fl = unsafe { sqrtf(fx * fx + fy * fy + fz * fz) };
    fx /= fl;
    fy /= fl;
    fz /= fl;
    let (ux0, uy0, uz0) = (0.0f32, 1.0f32, 0.0f32);
    let mut sx = fy * uz0 - fz * uy0;
    let mut sy = fz * ux0 - fx * uz0;
    let mut sz = fx * uy0 - fy * ux0;
    let sl = unsafe { sqrtf(sx * sx + sy * sy + sz * sz) };
    sx /= sl;
    sy /= sl;
    sz /= sl;
    let ux = sy * fz - sz * fy;
    let uy = sz * fx - sx * fz;
    let uz = sx * fy - sy * fx;
    m.fill(0.0);
    m[0] = sx;
    m[1] = ux;
    m[2] = -fx;
    m[4] = sy;
    m[5] = uy;
    m[6] = -fy;
    m[8] = sz;
    m[9] = uz;
    m[10] = -fz;
    m[12] = -(sx * ex + sy * ey + sz * ez);
    m[13] = -(ux * ex + uy * ey + uz * ez);
    m[14] = fx * ex + fy * ey + fz * ez;
    m[15] = 1.0;
}

fn perspective(m: &mut [f32; 16], fovy_deg: f32, aspect: f32, n: f32, f: f32) {
    let t = unsafe { tanf(fovy_deg * 3.14159265358979323846f32 / 360.0) };
    m.fill(0.0);
    m[0] = 1.0 / (aspect * t);
    m[5] = 1.0 / t;
    m[10] = -(f + n) / (f - n);
    m[11] = -1.0;
    m[14] = -(2.0 * f * n) / (f - n);
}

fn mul_mat(o: &mut [f32; 16], a: &[f32; 16], b: &[f32; 16]) {
    for c in 0..4 {
        for r in 0..4 {
            o[c * 4 + r] = a[r] * b[c * 4] + a[4 + r] * b[c * 4 + 1] + a[8 + r] * b[c * 4 + 2]
                + a[12 + r] * b[c * 4 + 3];
        }
    }
}

fn qpc_seconds() -> f64 {
    static INV: AtomicU64 = AtomicU64::new(0);
    let mut inv = f64::from_bits(INV.load(Ordering::Relaxed));
    unsafe {
        if inv == 0.0 {
            let mut f = 0i64;
            if QueryPerformanceFrequency(&mut f).is_err() {
                die("qpc");
            }
            inv = 1.0 / (f as f64);
            INV.store(inv.to_bits(), Ordering::Relaxed);
        }
        let mut c = 0i64;
        let _ = QueryPerformanceCounter(&mut c);
        (c as f64) * inv
    }
}

fn process_cpu_seconds() -> f64 {
    unsafe {
        let mut c = FILETIME::default();
        let mut e = FILETIME::default();
        let mut k = FILETIME::default();
        let mut u = FILETIME::default();
        if GetProcessTimes(GetCurrentProcess(), &mut c, &mut e, &mut k, &mut u).is_err() {
            return 0.0;
        }
        let ticks = |t: FILETIME| ((t.dwHighDateTime as u64) << 32) | (t.dwLowDateTime as u64);
        (ticks(k) + ticks(u)) as f64 * 1e-7
    }
}

unsafe extern "system" fn wnd_proc(hwnd: HWND, msg: u32, wp: WPARAM, lp: LPARAM) -> LRESULT {
    if msg == WM_CLOSE || (msg == WM_KEYDOWN && wp.0 == VK_ESCAPE.0 as usize) {
        QUIT.store(true, Ordering::Relaxed);
        return LRESULT(0);
    }
    if msg == WM_DESTROY {
        PostQuitMessage(0);
        return LRESULT(0);
    }
    DefWindowProcW(hwnd, msg, wp, lp)
}

fn pump() {
    unsafe {
        let mut msg = MSG::default();
        while PeekMessageW(&mut msg, None, 0, 0, PM_REMOVE).as_bool() {
            if msg.message == WM_QUIT {
                QUIT.store(true, Ordering::Relaxed);
            }
            let _ = TranslateMessage(&msg);
            DispatchMessageW(&msg);
        }
    }
}

fn print_check(tag: &str, m: &[f32]) {
    let tag = CString::new(tag).unwrap_or_else(|_| die("tag"));
    unsafe {
        printf(c"CHECK %s".as_ptr(), tag.as_ptr());
        for i in 0..16 {
            printf(c" %.8f".as_ptr(), m[i] as f64);
        }
        printf(c"\n".as_ptr());
    }
}

fn c_atoi(s: &str) -> i32 {
    let c = CString::new(s).unwrap_or_else(|_| CString::new("0").unwrap());
    unsafe { atoi(c.as_ptr()) }
}

fn c_atof(s: &str) -> f64 {
    let c = CString::new(s).unwrap_or_else(|_| CString::new("0").unwrap());
    unsafe { atof(c.as_ptr()) }
}

fn main() {
    let mut args = std::env::args();
    let _exe = args.next();
    let mut grid = DEFAULT_GRID;
    let mut measure_sec = 10.0f64;
    if let Some(s) = args.next() {
        grid = c_atoi(&s);
    }
    if let Some(s) = args.next() {
        measure_sec = c_atof(&s);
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

    unsafe {
        if let Ok(input) = GetStdHandle(STD_INPUT_HANDLE) {
            let mut mode = CONSOLE_MODE(0);
            if GetConsoleMode(input, &mut mode).is_ok() {
                let _ = SetConsoleMode(input, (mode | ENABLE_EXTENDED_FLAGS) & !ENABLE_QUICK_EDIT_MODE);
            }
        }
    }

    let inst = unsafe { GetModuleHandleW(PCWSTR::null()) }.unwrap_or_else(|_| die("GetModuleHandle"));
    let hinst = HINSTANCE(inst.0);
    let cursor = unsafe { LoadCursorW(None, IDC_ARROW) }.unwrap_or(HCURSOR(ptr::null_mut()));
    let wc = WNDCLASSW {
        style: CS_OWNDC,
        lpfnWndProc: Some(wnd_proc),
        hInstance: hinst,
        hCursor: cursor,
        lpszClassName: w!("CubeBenchRust"),
        ..Default::default()
    };
    if unsafe { RegisterClassW(&wc) } == 0 {
        die("RegisterClass");
    }

    let mut rect = RECT {
        left: 0,
        top: 0,
        right: WIDTH,
        bottom: HEIGHT,
    };
    let style = WS_OVERLAPPEDWINDOW | WS_VISIBLE;
    unsafe {
        let _ = AdjustWindowRect(&mut rect, style, false);
    }
    let hwnd = unsafe {
        CreateWindowExW(
            WINDOW_EX_STYLE(0),
            w!("CubeBenchRust"),
            w!("3D bench rust"),
            style,
            CW_USEDEFAULT,
            CW_USEDEFAULT,
            rect.right - rect.left,
            rect.bottom - rect.top,
            None,
            None,
            Some(hinst),
            None,
        )
    }
    .unwrap_or_else(|_| die("CreateWindow"));

    let dc = unsafe { GetDC(Some(hwnd)) };
    if dc.is_invalid() {
        die("GetDC");
    }
    let (rc, gl) = create_context(dc);

    let mut client = RECT::default();
    if unsafe { GetClientRect(hwnd, &mut client) }.is_err() {
        die("GetClientRect");
    }
    let vw = client.right - client.left;
    let vh = client.bottom - client.top;

    let vs = compile_shader(&gl, GL_VERTEX_SHADER, VS_SRC);
    let fs = compile_shader(&gl, GL_FRAGMENT_SHADER, FS_SRC);
    let prog = unsafe { (gl.create_program)() };
    unsafe {
        (gl.attach_shader)(prog, vs);
        (gl.attach_shader)(prog, fs);
        (gl.link_program)(prog);
        let mut linked = 0i32;
        (gl.get_program_iv)(prog, GL_LINK_STATUS, &mut linked);
        if linked == 0 {
            eprintln!("link: {}", shader_log(gl.get_program_info_log, prog));
            die("link");
        }
        (gl.delete_shader)(vs);
        (gl.delete_shader)(fs);
        (gl.use_program)(prog);
    }
    let loc_vp = unsafe {
        let name = CString::new("u_vp").unwrap();
        (gl.get_uniform_location)(prog, name.as_ptr())
    };

    let mut cube = [0f32; 36 * 6];
    let mut vn = 0usize;
    push_face(&mut cube, &mut vn, 0.0, 0.0, 1.0, (-0.5, -0.5, 0.5), (0.5, -0.5, 0.5), (0.5, 0.5, 0.5), (-0.5, 0.5, 0.5));
    push_face(&mut cube, &mut vn, 0.0, 0.0, -1.0, (0.5, -0.5, -0.5), (-0.5, -0.5, -0.5), (-0.5, 0.5, -0.5), (0.5, 0.5, -0.5));
    push_face(&mut cube, &mut vn, 0.0, 1.0, 0.0, (-0.5, 0.5, 0.5), (0.5, 0.5, 0.5), (0.5, 0.5, -0.5), (-0.5, 0.5, -0.5));
    push_face(&mut cube, &mut vn, 0.0, -1.0, 0.0, (-0.5, -0.5, -0.5), (0.5, -0.5, -0.5), (0.5, -0.5, 0.5), (-0.5, -0.5, 0.5));
    push_face(&mut cube, &mut vn, 1.0, 0.0, 0.0, (0.5, -0.5, 0.5), (0.5, -0.5, -0.5), (0.5, 0.5, -0.5), (0.5, 0.5, 0.5));
    push_face(&mut cube, &mut vn, -1.0, 0.0, 0.0, (-0.5, -0.5, -0.5), (-0.5, -0.5, 0.5), (-0.5, 0.5, 0.5), (-0.5, 0.5, -0.5));
    debug_assert_eq!(vn, 36 * 6);

    let mut vao = 0u32;
    let mut vbo = 0u32;
    let mut ibo = 0u32;
    let mat_bytes = (count as isize) * 16 * (std::mem::size_of::<f32>() as isize);
    unsafe {
        (gl.gen_vertex_arrays)(1, &mut vao);
        (gl.bind_vertex_array)(vao);
        (gl.gen_buffers)(1, &mut vbo);
        (gl.bind_buffer)(GL_ARRAY_BUFFER, vbo);
        (gl.buffer_data)(
            GL_ARRAY_BUFFER,
            std::mem::size_of_val(&cube) as isize,
            cube.as_ptr() as *const core::ffi::c_void,
            GL_STATIC_DRAW,
        );
        (gl.enable_vertex_attrib_array)(0);
        (gl.vertex_attrib_pointer)(0, 3, GL_FLOAT, 0, 24, ptr::null());
        (gl.enable_vertex_attrib_array)(1);
        (gl.vertex_attrib_pointer)(1, 3, GL_FLOAT, 0, 24, 12 as *const core::ffi::c_void);

        (gl.gen_buffers)(1, &mut ibo);
        (gl.bind_buffer)(GL_ARRAY_BUFFER, ibo);
        (gl.buffer_data)(GL_ARRAY_BUFFER, mat_bytes, ptr::null(), GL_STREAM_DRAW);
        for col in 0..4 {
            let loc = (2 + col) as u32;
            (gl.enable_vertex_attrib_array)(loc);
            (gl.vertex_attrib_pointer)(
                loc,
                4,
                GL_FLOAT,
                0,
                64,
                (col * 16) as *const core::ffi::c_void,
            );
            (gl.vertex_attrib_divisor)(loc, 1);
        }
    }

    let mut base = Aligned::<Base>::new_zeroed(count as usize);
    let mut mats = Aligned::<f32>::new_zeroed(count as usize * 16);
    let origin = (grid as f32 - 1.0) * 0.5;
    {
        let b = base.as_mut_slice();
        for i in 0..count {
            let iu = i as usize;
            let x = i % grid;
            let y = (i / grid) % grid;
            let z = i / (grid * grid);
            b[iu].x = (x as f32 - origin) * SPACING;
            b[iu].y = (y as f32 - origin) * SPACING;
            b[iu].z = (z as f32 - origin) * SPACING;
            b[iu].spin = 0.6 + (i % 97) as f32 * 0.015;
            b[iu].phase = (i % 1024) as f32 * 0.01;
        }
    }

    let extent = origin * SPACING;
    let mut view = [0f32; 16];
    let mut proj = [0f32; 16];
    let mut vp = [0f32; 16];
    look_at(&mut view, extent * 0.35, extent * 0.85, extent * 1.85, 0.0, 0.0, 0.0);
    let aspect = if vh > 0 { (vw as f32) / (vh as f32) } else { 1.0 };
    perspective(&mut proj, 50.0, aspect, 0.05, extent * 8.0 + 50.0);
    mul_mat(&mut vp, &proj, &view);

    unsafe {
        glEnable(GL_DEPTH_TEST);
        glDepthFunc(GL_LESS);
        glEnable(GL_CULL_FACE);
        glCullFace(GL_BACK);
        glFrontFace(GL_CCW);
        glViewport(0, 0, vw, vh);
        glClearColor(0.05, 0.06, 0.08, 1.0);
        (gl.uniform_matrix4fv)(loc_vp, 1, 0, vp.as_ptr());
    }

    fill_mats(mats.as_mut_slice(), base.as_slice(), count, 1.0);
    print_check("i0", &mats.as_slice()[..16]);
    if count > 1 {
        print_check("i1", &mats.as_slice()[16..32]);
    }
    flush_stdout();

    let mut time_q = [0u32; 3];
    let mut sample_q = 0u32;
    unsafe {
        (gl.gen_queries)(3, time_q.as_mut_ptr());
        (gl.gen_queries)(1, &mut sample_q);
    }
    let mut slot = 0i32;
    let mut armed = 0i32;
    let mut sample_read = false;
    let mut samples_passed = 0u64;
    let mut pixel_r = -1i32;
    let mut pixel_g = -1i32;
    let mut pixel_b = -1i32;
    let mut first_err = 0u32;
    let mut gpu_sum = 0.0f64;
    let mut gpu_n = 0i32;
    let mut update_sum = 0.0f64;
    let mut frame_sum = 0.0f64;
    let mut frames = 0i32;
    let mut measuring = false;
    let mut measure_t0 = 0.0f64;
    let mut cpu_t0 = 0.0f64;
    let t_start = qpc_seconds();

    unsafe {
        printf(c"READY lang=rust grid=%d count=%d\n".as_ptr(), grid, count);
    }
    flush_stdout();

    while !QUIT.load(Ordering::Relaxed) {
        pump();
        if QUIT.load(Ordering::Relaxed) {
            break;
        }
        let now = qpc_seconds();
        let elapsed = now - t_start;
        if !measuring && elapsed >= WARMUP {
            measuring = true;
            measure_t0 = qpc_seconds();
            cpu_t0 = process_cpu_seconds();
            gpu_sum = 0.0;
            gpu_n = 0;
            update_sum = 0.0;
            frame_sum = 0.0;
            frames = 0;
        }
        if measuring && (qpc_seconds() - measure_t0) >= measure_sec {
            break;
        }

        let frame_t0 = qpc_seconds();
        let record = measuring;
        let sim_t = (now - t_start) as f32;

        let up0 = qpc_seconds();
        fill_mats(mats.as_mut_slice(), base.as_slice(), count, sim_t);
        unsafe {
            (gl.bind_buffer)(GL_ARRAY_BUFFER, ibo);
            (gl.buffer_data)(GL_ARRAY_BUFFER, mat_bytes, ptr::null(), GL_STREAM_DRAW);
            (gl.buffer_sub_data)(
                GL_ARRAY_BUFFER,
                0,
                mat_bytes,
                mats.ptr.as_ptr() as *const core::ffi::c_void,
            );
        }
        let up1 = qpc_seconds();

        let capture = !sample_read && elapsed > 0.35;
        let qslot = (slot % 3) as usize;
        unsafe {
            if !capture {
                (gl.begin_query)(GL_TIME_ELAPSED, time_q[qslot]);
            } else {
                (gl.begin_query)(GL_SAMPLES_PASSED, sample_q);
            }
            glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
            (gl.bind_vertex_array)(vao);
            (gl.draw_arrays_instanced)(GL_TRIANGLES, 0, 36, count);
            if capture {
                (gl.end_query)(GL_SAMPLES_PASSED);
                glFinish();
                let mut passed = 0u64;
                (gl.get_query_object_ui64v)(sample_q, GL_QUERY_RESULT, &mut passed);
                samples_passed = passed;
                let mut px = [0u8; 4];
                glReadPixels(
                    vw / 2,
                    vh / 2,
                    1,
                    1,
                    GL_RGBA,
                    GL_UNSIGNED_BYTE,
                    px.as_mut_ptr() as *mut core::ffi::c_void,
                );
                pixel_r = px[0] as i32;
                pixel_g = px[1] as i32;
                pixel_b = px[2] as i32;
                first_err = glGetError();
                sample_read = true;
            } else {
                (gl.end_query)(GL_TIME_ELAPSED);
            }
            let _ = SwapBuffers(dc);
        }

        if !capture && armed >= 2 {
            let prev = ((slot + 1) % 3) as usize;
            let mut ns = 0u64;
            unsafe {
                (gl.get_query_object_ui64v)(time_q[prev], GL_QUERY_RESULT, &mut ns);
            }
            if record {
                gpu_sum += (ns as f64) * 1e-6;
                gpu_n += 1;
            }
        }
        if !capture {
            slot += 1;
            if armed < 3 {
                armed += 1;
            }
        }

        let frame_t1 = qpc_seconds();
        if record {
            update_sum += (up1 - up0) * 1e3;
            frame_sum += (frame_t1 - frame_t0) * 1e3;
            frames += 1;
        }
    }

    let wall = qpc_seconds() - measure_t0;
    let cpu = process_cpu_seconds() - cpu_t0;
    let fps = if frames > 0 && wall > 0.0 {
        (frames as f64) / wall
    } else {
        0.0
    };
    let cpu_pct = if wall > 0.0 { (cpu / wall) * 100.0 } else { 0.0 };
    let upd = if frames > 0 { update_sum / (frames as f64) } else { 0.0 };
    let frm = if frames > 0 { frame_sum / (frames as f64) } else { 0.0 };
    let gpu = if gpu_n > 0 { gpu_sum / (gpu_n as f64) } else { 0.0 };
    unsafe {
        printf(
            c"BENCH lang=rust grid=%d count=%d width=%d height=%d frames=%d wall_s=%.6f fps=%.2f cpu_update_ms=%.4f cpu_frame_ms=%.4f gpu_ms=%.4f cpu_process_pct=%.2f samples=%llu pixel=%d,%d,%d gl_error=%u\n".as_ptr(),
            grid,
            count,
            vw,
            vh,
            frames,
            wall,
            fps,
            upd,
            frm,
            gpu,
            cpu_pct,
            samples_passed,
            pixel_r,
            pixel_g,
            pixel_b,
            first_err,
        );
    }
    flush_stdout();

    unsafe {
        let _ = wglMakeCurrent(HDC(ptr::null_mut()), HGLRC(ptr::null_mut()));
        let _ = wglDeleteContext(rc);
        ReleaseDC(Some(hwnd), dc);
        let _ = DestroyWindow(hwnd);
    }
    drop(mats);
    drop(base);
    exit(if frames > 0 { 0 } else { 1 });
}
