// Spinning-cube OpenGL stress. Same scene in the Rust and Goose repos.
//
// Window 1280x720, OpenGL 4.5 core, vsync off.
// GRID^3 instanced unit cubes, one draw per frame.
// Model matrix (column-major), SCALE = 0.45:
//   ay = time * spin + phase
//   ax = ay * 0.73
//   Ry * Rx * scale, then translation in column 3
//   col0 = ( cy*SCALE,  0,        -sy*SCALE, 0)
//   col1 = ( sy*sx*SCALE, cx*SCALE, cy*sx*SCALE, 0)
//   col2 = ( sy*cx*SCALE,-sx*SCALE, cy*cx*SCALE, 0)
//   col3 = ( x, y, z, 1)
// Positions are centered on a GRID lattice with SPACING 1.25.
// spin = 0.6 + (i % 97) * 0.015
// phase = (i % 1024) * 0.01
// Defaults: grid 64 (262144 cubes), 2s warmup, 10s measure.
// Args: cube_bench.exe [grid] [measure_seconds]

#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#define UNICODE
#define _UNICODE
#include <windows.h>
#include <GL/gl.h>

#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>

static constexpr int kWidth = 1280;
static constexpr int kHeight = 720;
static constexpr float kSpacing = 1.25f;
static constexpr float kScale = 0.45f;
static constexpr double kWarmup = 2.0;
static constexpr int kDefaultGrid = 64;

using GLsizeiptr = ptrdiff_t;
using GLintptr = ptrdiff_t;
using GLchar = char;
using GLuint64 = unsigned long long;

#define GL_FUNC(ret, name, ...)                 \
  using name##_fn = ret(APIENTRY*)(__VA_ARGS__); \
  static name##_fn name = nullptr

GL_FUNC(GLuint, glCreateShader, GLenum);
GL_FUNC(void, glShaderSource, GLuint, GLsizei, const GLchar* const*, const GLint*);
GL_FUNC(void, glCompileShader, GLuint);
GL_FUNC(void, glGetShaderiv, GLuint, GLenum, GLint*);
GL_FUNC(void, glGetShaderInfoLog, GLuint, GLsizei, GLsizei*, GLchar*);
GL_FUNC(void, glDeleteShader, GLuint);
GL_FUNC(GLuint, glCreateProgram);
GL_FUNC(void, glAttachShader, GLuint, GLuint);
GL_FUNC(void, glLinkProgram, GLuint);
GL_FUNC(void, glGetProgramiv, GLuint, GLenum, GLint*);
GL_FUNC(void, glGetProgramInfoLog, GLuint, GLsizei, GLsizei*, GLchar*);
GL_FUNC(void, glUseProgram, GLuint);
GL_FUNC(void, glDeleteProgram, GLuint);
GL_FUNC(GLint, glGetUniformLocation, GLuint, const GLchar*);
GL_FUNC(void, glUniformMatrix4fv, GLint, GLsizei, GLboolean, const GLfloat*);
GL_FUNC(void, glGenVertexArrays, GLsizei, GLuint*);
GL_FUNC(void, glBindVertexArray, GLuint);
GL_FUNC(void, glGenBuffers, GLsizei, GLuint*);
GL_FUNC(void, glBindBuffer, GLenum, GLuint);
GL_FUNC(void, glBufferData, GLenum, GLsizeiptr, const void*, GLenum);
GL_FUNC(void, glBufferSubData, GLenum, GLintptr, GLsizeiptr, const void*);
GL_FUNC(void, glEnableVertexAttribArray, GLuint);
GL_FUNC(void, glVertexAttribPointer, GLuint, GLint, GLenum, GLboolean, GLsizei, const void*);
GL_FUNC(void, glVertexAttribDivisor, GLuint, GLuint);
GL_FUNC(void, glDrawArraysInstanced, GLenum, GLint, GLsizei, GLsizei);
GL_FUNC(void, glGenQueries, GLsizei, GLuint*);
GL_FUNC(void, glBeginQuery, GLenum, GLuint);
GL_FUNC(void, glEndQuery, GLenum);
GL_FUNC(void, glGetQueryObjectiv, GLuint, GLenum, GLint*);
GL_FUNC(void, glGetQueryObjectui64v, GLuint, GLenum, GLuint64*);

using PFNWGLCREATECONTEXTATTRIBSARB = HGLRC(WINAPI*)(HDC, HGLRC, const int*);
using PFNWGLSWAPINTERVALEXT = BOOL(WINAPI*)(int);

static PFNWGLCREATECONTEXTATTRIBSARB wglCreateContextAttribsARB_ = nullptr;
static PFNWGLSWAPINTERVALEXT wglSwapIntervalEXT_ = nullptr;

static constexpr GLenum GL_COMPILE_STATUS_ = 0x8B81;
static constexpr GLenum GL_LINK_STATUS_ = 0x8B82;
static constexpr GLenum GL_INFO_LOG_LENGTH_ = 0x8B84;
static constexpr GLenum GL_VERTEX_SHADER_ = 0x8B31;
static constexpr GLenum GL_FRAGMENT_SHADER_ = 0x8B30;
static constexpr GLenum GL_ARRAY_BUFFER_ = 0x8892;
static constexpr GLenum GL_STATIC_DRAW_ = 0x88E4;
static constexpr GLenum GL_STREAM_DRAW_ = 0x88E0;
static constexpr GLenum GL_TIME_ELAPSED_ = 0x88BF;
static constexpr GLenum GL_SAMPLES_PASSED_ = 0x8914;
static constexpr GLenum GL_QUERY_RESULT_ = 0x8866;
static constexpr int WGL_CONTEXT_MAJOR_VERSION_ARB_ = 0x2091;
static constexpr int WGL_CONTEXT_MINOR_VERSION_ARB_ = 0x2092;
static constexpr int WGL_CONTEXT_PROFILE_MASK_ARB_ = 0x9126;
static constexpr int WGL_CONTEXT_CORE_PROFILE_BIT_ARB_ = 0x00000001;

static HWND g_hwnd = nullptr;
static bool g_quit = false;

static void die(const char* msg) {
  std::fprintf(stderr, "error: %s\n", msg);
  std::exit(1);
}

static LRESULT CALLBACK wnd_proc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
  if (msg == WM_CLOSE || (msg == WM_KEYDOWN && wp == VK_ESCAPE)) {
    g_quit = true;
    return 0;
  }
  if (msg == WM_DESTROY) {
    PostQuitMessage(0);
    return 0;
  }
  return DefWindowProcW(hwnd, msg, wp, lp);
}

static void* load_gl(const char* name) {
  void* p = reinterpret_cast<void*>(wglGetProcAddress(name));
  if (!p || p == reinterpret_cast<void*>(1) || p == reinterpret_cast<void*>(2) ||
      p == reinterpret_cast<void*>(3) || p == reinterpret_cast<void*>(-1)) {
    HMODULE lib = GetModuleHandleW(L"opengl32.dll");
    p = reinterpret_cast<void*>(GetProcAddress(lib, name));
  }
  if (!p) {
    std::fprintf(stderr, "error: missing GL entry %s\n", name);
    std::exit(1);
  }
  return p;
}

#define LOAD(name) name = reinterpret_cast<name##_fn>(load_gl(#name))

static void load_gl_funcs() {
  LOAD(glCreateShader);
  LOAD(glShaderSource);
  LOAD(glCompileShader);
  LOAD(glGetShaderiv);
  LOAD(glGetShaderInfoLog);
  LOAD(glDeleteShader);
  LOAD(glCreateProgram);
  LOAD(glAttachShader);
  LOAD(glLinkProgram);
  LOAD(glGetProgramiv);
  LOAD(glGetProgramInfoLog);
  LOAD(glUseProgram);
  LOAD(glDeleteProgram);
  LOAD(glGetUniformLocation);
  LOAD(glUniformMatrix4fv);
  LOAD(glGenVertexArrays);
  LOAD(glBindVertexArray);
  LOAD(glGenBuffers);
  LOAD(glBindBuffer);
  LOAD(glBufferData);
  LOAD(glBufferSubData);
  LOAD(glEnableVertexAttribArray);
  LOAD(glVertexAttribPointer);
  LOAD(glVertexAttribDivisor);
  LOAD(glDrawArraysInstanced);
  LOAD(glGenQueries);
  LOAD(glBeginQuery);
  LOAD(glEndQuery);
  LOAD(glGetQueryObjectiv);
  LOAD(glGetQueryObjectui64v);
  wglCreateContextAttribsARB_ =
      reinterpret_cast<PFNWGLCREATECONTEXTATTRIBSARB>(load_gl("wglCreateContextAttribsARB"));
  wglSwapIntervalEXT_ = reinterpret_cast<PFNWGLSWAPINTERVALEXT>(load_gl("wglSwapIntervalEXT"));
}

static HGLRC create_context(HDC dc) {
  PIXELFORMATDESCRIPTOR pfd = {};
  pfd.nSize = sizeof(pfd);
  pfd.nVersion = 1;
  pfd.dwFlags = PFD_DRAW_TO_WINDOW | PFD_SUPPORT_OPENGL | PFD_DOUBLEBUFFER;
  pfd.iPixelType = PFD_TYPE_RGBA;
  pfd.cColorBits = 32;
  pfd.cDepthBits = 24;
  pfd.cStencilBits = 8;
  pfd.iLayerType = PFD_MAIN_PLANE;
  int fmt = ChoosePixelFormat(dc, &pfd);
  if (!fmt || !SetPixelFormat(dc, fmt, &pfd)) die("SetPixelFormat");
  HGLRC legacy = wglCreateContext(dc);
  if (!legacy || !wglMakeCurrent(dc, legacy)) die("legacy context");
  load_gl_funcs();
  const int attrs[] = {
      WGL_CONTEXT_MAJOR_VERSION_ARB_, 4,
      WGL_CONTEXT_MINOR_VERSION_ARB_, 5,
      WGL_CONTEXT_PROFILE_MASK_ARB_, WGL_CONTEXT_CORE_PROFILE_BIT_ARB_,
      0};
  HGLRC core = wglCreateContextAttribsARB_(dc, nullptr, attrs);
  wglMakeCurrent(nullptr, nullptr);
  wglDeleteContext(legacy);
  if (!core || !wglMakeCurrent(dc, core)) die("OpenGL 4.5 context");
  wglSwapIntervalEXT_(0);
  return core;
}

static GLuint compile_shader(GLenum type, const char* src) {
  GLuint sh = glCreateShader(type);
  glShaderSource(sh, 1, &src, nullptr);
  glCompileShader(sh);
  GLint ok = 0;
  glGetShaderiv(sh, GL_COMPILE_STATUS_, &ok);
  if (!ok) {
    char log[2048];
    glGetShaderInfoLog(sh, sizeof(log), nullptr, log);
    std::fprintf(stderr, "shader: %s\n", log);
    die("shader compile");
  }
  return sh;
}

static const char* kVs = R"GLSL(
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
)GLSL";

static const char* kFs = R"GLSL(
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
)GLSL";

struct Base {
  float x, y, z, spin, phase;
};

// In-program sine for the OWN_MATH build. Cephes single-precision minimax
// (Stephen L. Moshier) on [-pi/4, pi/4], after a Cody-Waite reduction by pi/4. The Rust feature
// `ownmath` and main_ownmath.goose use these same f32 constants and the same
// steps. Four calls per cube stay, so the loop shape matches the library-sine
// fill. Angles in this scene stay under 40 radians.
static void own_reduce(float x, float* r, int* q) {
  const float ax = x < 0.0f ? -x : x;
  const float y = ax * 0x1.45f306p0f;
  int j = (int)y;
  j = (j + 1) & ~1;
  const float yf = (float)j;
  *r = ((ax - yf * 0x1.920000p-1f) - yf * 0x1.fb4000p-13f) - yf * 0x1.4442d2p-25f;
  *q = j;
}

static float own_eval(float rr, int q) {
  const float z = rr * rr;
  const float s = rr + (rr * z) * (-0x1.555546p-3f + z * (0x1.11073cp-7f + z * -0x1.9943f2p-13f));
  const float c = 1.0f + z * (-0.5f + z * (0x1.55554ap-5f + z * (-0x1.6c0c34p-10f + z * 0x1.99eb9cp-16f)));
  float y = (q & 2) == 0 ? s : c;
  if (q & 4) y = -y;
  return y;
}

static float own_sin(float x) {
  float r;
  int q;
  own_reduce(x, &r, &q);
  const float y = own_eval(r, q);
  return x < 0.0f ? -y : y;
}

static float own_cos(float x) {
  float r;
  int q;
  own_reduce(x, &r, &q);
  return own_eval(r, q + 2);
}

static void fill_mats(float* __restrict mats, const Base* __restrict base, int count, float time) {
  for (int i = 0; i < count; ++i) {
    const float ay = time * base[i].spin + base[i].phase;
    const float ax = ay * 0.73f;
#if defined(OWN_MATH)
    const float cy = own_cos(ay);
    const float sy = own_sin(ay);
    const float cx = own_cos(ax);
    const float sx = own_sin(ax);
#else
    const float cy = std::cos(ay);
    const float sy = std::sin(ay);
    const float cx = std::cos(ax);
    const float sx = std::sin(ax);
#endif
    float* m = mats + (static_cast<size_t>(i) << 4);
    m[0] = cy * kScale;
    m[1] = 0.0f;
    m[2] = -sy * kScale;
    m[3] = 0.0f;
    m[4] = sy * sx * kScale;
    m[5] = cx * kScale;
    m[6] = cy * sx * kScale;
    m[7] = 0.0f;
    m[8] = sy * cx * kScale;
    m[9] = -sx * kScale;
    m[10] = cy * cx * kScale;
    m[11] = 0.0f;
    m[12] = base[i].x;
    m[13] = base[i].y;
    m[14] = base[i].z;
    m[15] = 1.0f;
  }
}

static void push_face(float* v, int& n, float nx, float ny, float nz,
                      float x0, float y0, float z0, float x1, float y1, float z1,
                      float x2, float y2, float z2, float x3, float y3, float z3) {
  const float p[4][3] = {{x0, y0, z0}, {x1, y1, z1}, {x2, y2, z2}, {x3, y3, z3}};
  const int idx[6] = {0, 1, 2, 0, 2, 3};
  for (int k = 0; k < 6; ++k) {
    const float* c = p[idx[k]];
    v[n++] = c[0];
    v[n++] = c[1];
    v[n++] = c[2];
    v[n++] = nx;
    v[n++] = ny;
    v[n++] = nz;
  }
}

static void look_at(float* m, float ex, float ey, float ez, float tx, float ty, float tz) {
  float fx = tx - ex, fy = ty - ey, fz = tz - ez;
  float fl = std::sqrt(fx * fx + fy * fy + fz * fz);
  fx /= fl;
  fy /= fl;
  fz /= fl;
  float ux = 0, uy = 1, uz = 0;
  float sx = fy * uz - fz * uy;
  float sy = fz * ux - fx * uz;
  float sz = fx * uy - fy * ux;
  float sl = std::sqrt(sx * sx + sy * sy + sz * sz);
  sx /= sl;
  sy /= sl;
  sz /= sl;
  ux = sy * fz - sz * fy;
  uy = sz * fx - sx * fz;
  uz = sx * fy - sy * fx;
  std::memset(m, 0, 16 * sizeof(float));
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
  m[15] = 1.0f;
}

static void perspective(float* m, float fovy_deg, float aspect, float n, float f) {
  const float t = std::tan(fovy_deg * 3.14159265358979323846f / 360.0f);
  std::memset(m, 0, 16 * sizeof(float));
  m[0] = 1.0f / (aspect * t);
  m[5] = 1.0f / t;
  m[10] = -(f + n) / (f - n);
  m[11] = -1.0f;
  m[14] = -(2.0f * f * n) / (f - n);
}

static void mul_mat(float* o, const float* a, const float* b) {
  for (int c = 0; c < 4; ++c) {
    for (int r = 0; r < 4; ++r) {
      o[c * 4 + r] = a[r] * b[c * 4 + 0] + a[4 + r] * b[c * 4 + 1] + a[8 + r] * b[c * 4 + 2] +
                     a[12 + r] * b[c * 4 + 3];
    }
  }
}

static double qpc_seconds() {
  static double inv = 0;
  if (inv == 0) {
    LARGE_INTEGER f;
    QueryPerformanceFrequency(&f);
    inv = 1.0 / static_cast<double>(f.QuadPart);
  }
  LARGE_INTEGER c;
  QueryPerformanceCounter(&c);
  return static_cast<double>(c.QuadPart) * inv;
}

static double process_cpu_seconds() {
  FILETIME c, e, k, u;
  if (!GetProcessTimes(GetCurrentProcess(), &c, &e, &k, &u)) return 0;
  auto ticks = [](const FILETIME& t) {
    return (static_cast<unsigned long long>(t.dwHighDateTime) << 32) | t.dwLowDateTime;
  };
  return static_cast<double>(ticks(k) + ticks(u)) * 1e-7;
}

static void pump() {
  MSG msg;
  while (PeekMessageW(&msg, nullptr, 0, 0, PM_REMOVE)) {
    if (msg.message == WM_QUIT) g_quit = true;
    TranslateMessage(&msg);
    DispatchMessageW(&msg);
  }
}

static void print_check(const char* tag, const float* m) {
  std::printf("CHECK %s", tag);
  for (int i = 0; i < 16; ++i) std::printf(" %.8f", m[i]);
  std::printf("\n");
}

int main(int argc, char** argv) {
  int grid = kDefaultGrid;
  double measure_sec = 10.0;
  if (argc >= 2) grid = std::atoi(argv[1]);
  if (argc >= 3) measure_sec = std::atof(argv[2]);
  if (grid < 1) grid = 1;
  if (grid > 128) grid = 128;
  if (measure_sec < 0.5) measure_sec = 0.5;
  const int count = grid * grid * grid;

  HANDLE in = GetStdHandle(STD_INPUT_HANDLE);
  DWORD mode = 0;
  if (GetConsoleMode(in, &mode)) {
    SetConsoleMode(in, (mode | ENABLE_EXTENDED_FLAGS) & ~ENABLE_QUICK_EDIT_MODE);
  }

  HINSTANCE inst = GetModuleHandleW(nullptr);
  WNDCLASSW wc = {};
  wc.lpfnWndProc = wnd_proc;
  wc.hInstance = inst;
  wc.lpszClassName = L"CubeBenchCpp";
  wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
  wc.style = CS_OWNDC;
  if (!RegisterClassW(&wc)) die("RegisterClass");

  RECT rect = {0, 0, kWidth, kHeight};
  const DWORD style = WS_OVERLAPPEDWINDOW | WS_VISIBLE;
  AdjustWindowRect(&rect, style, FALSE);
  g_hwnd = CreateWindowExW(0, wc.lpszClassName, L"3D bench cpp", style, CW_USEDEFAULT, CW_USEDEFAULT,
                           rect.right - rect.left, rect.bottom - rect.top, nullptr, nullptr, inst, nullptr);
  if (!g_hwnd) die("CreateWindow");
  HDC dc = GetDC(g_hwnd);
  HGLRC rc = create_context(dc);

  RECT client;
  GetClientRect(g_hwnd, &client);
  const int vw = client.right - client.left;
  const int vh = client.bottom - client.top;

  GLuint vs = compile_shader(GL_VERTEX_SHADER_, kVs);
  GLuint fs = compile_shader(GL_FRAGMENT_SHADER_, kFs);
  GLuint prog = glCreateProgram();
  glAttachShader(prog, vs);
  glAttachShader(prog, fs);
  glLinkProgram(prog);
  GLint linked = 0;
  glGetProgramiv(prog, GL_LINK_STATUS_, &linked);
  if (!linked) {
    char log[2048];
    glGetProgramInfoLog(prog, sizeof(log), nullptr, log);
    std::fprintf(stderr, "link: %s\n", log);
    die("link");
  }
  glDeleteShader(vs);
  glDeleteShader(fs);
  glUseProgram(prog);
  const GLint loc_vp = glGetUniformLocation(prog, "u_vp");

  float cube[36 * 6];
  int vn = 0;
  push_face(cube, vn, 0, 0, 1, -0.5f, -0.5f, 0.5f, 0.5f, -0.5f, 0.5f, 0.5f, 0.5f, 0.5f, -0.5f, 0.5f, 0.5f);
  push_face(cube, vn, 0, 0, -1, 0.5f, -0.5f, -0.5f, -0.5f, -0.5f, -0.5f, -0.5f, 0.5f, -0.5f, 0.5f, 0.5f, -0.5f);
  push_face(cube, vn, 0, 1, 0, -0.5f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f, -0.5f, -0.5f, 0.5f, -0.5f);
  push_face(cube, vn, 0, -1, 0, -0.5f, -0.5f, -0.5f, 0.5f, -0.5f, -0.5f, 0.5f, -0.5f, 0.5f, -0.5f, -0.5f, 0.5f);
  push_face(cube, vn, 1, 0, 0, 0.5f, -0.5f, 0.5f, 0.5f, -0.5f, -0.5f, 0.5f, 0.5f, -0.5f, 0.5f, 0.5f, 0.5f);
  push_face(cube, vn, -1, 0, 0, -0.5f, -0.5f, -0.5f, -0.5f, -0.5f, 0.5f, -0.5f, 0.5f, 0.5f, -0.5f, 0.5f, -0.5f);

  GLuint vao = 0, vbo = 0, ibo = 0;
  glGenVertexArrays(1, &vao);
  glBindVertexArray(vao);
  glGenBuffers(1, &vbo);
  glBindBuffer(GL_ARRAY_BUFFER_, vbo);
  glBufferData(GL_ARRAY_BUFFER_, sizeof(cube), cube, GL_STATIC_DRAW_);
  glEnableVertexAttribArray(0);
  glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 24, reinterpret_cast<void*>(0));
  glEnableVertexAttribArray(1);
  glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 24, reinterpret_cast<void*>(12));

  const GLsizeiptr mat_bytes = static_cast<GLsizeiptr>(count) * 16 * static_cast<GLsizeiptr>(sizeof(float));
  glGenBuffers(1, &ibo);
  glBindBuffer(GL_ARRAY_BUFFER_, ibo);
  glBufferData(GL_ARRAY_BUFFER_, mat_bytes, nullptr, GL_STREAM_DRAW_);
  for (int col = 0; col < 4; ++col) {
    const GLuint loc = static_cast<GLuint>(2 + col);
    glEnableVertexAttribArray(loc);
    glVertexAttribPointer(loc, 4, GL_FLOAT, GL_FALSE, 64, reinterpret_cast<void*>(static_cast<uintptr_t>(col * 16)));
    glVertexAttribDivisor(loc, 1);
  }

  Base* base = static_cast<Base*>(_aligned_malloc(sizeof(Base) * static_cast<size_t>(count), 64));
  float* mats = static_cast<float*>(_aligned_malloc(static_cast<size_t>(mat_bytes), 64));
  if (!base || !mats) die("alloc");
  const float origin = (static_cast<float>(grid) - 1.0f) * 0.5f;
  for (int i = 0; i < count; ++i) {
    const int x = i % grid;
    const int y = (i / grid) % grid;
    const int z = i / (grid * grid);
    base[i].x = (static_cast<float>(x) - origin) * kSpacing;
    base[i].y = (static_cast<float>(y) - origin) * kSpacing;
    base[i].z = (static_cast<float>(z) - origin) * kSpacing;
    base[i].spin = 0.6f + static_cast<float>(i % 97) * 0.015f;
    base[i].phase = static_cast<float>(i % 1024) * 0.01f;
  }

  const float extent = origin * kSpacing;
  float view[16], proj[16], vp[16];
  look_at(view, extent * 0.35f, extent * 0.85f, extent * 1.85f, 0, 0, 0);
  const float aspect = vh > 0 ? static_cast<float>(vw) / static_cast<float>(vh) : 1.0f;
  perspective(proj, 50.0f, aspect, 0.05f, extent * 8.0f + 50.0f);
  mul_mat(vp, proj, view);

  glEnable(GL_DEPTH_TEST);
  glDepthFunc(GL_LESS);
  glEnable(GL_CULL_FACE);
  glCullFace(GL_BACK);
  glFrontFace(GL_CCW);
  glViewport(0, 0, vw, vh);
  glClearColor(0.05f, 0.06f, 0.08f, 1.0f);
  glUniformMatrix4fv(loc_vp, 1, GL_FALSE, vp);

  fill_mats(mats, base, count, 1.0f);
  print_check("i0", mats);
  if (count > 1) print_check("i1", mats + 16);
  std::fflush(stdout);

  GLuint time_q[3] = {};
  GLuint sample_q = 0;
  glGenQueries(3, time_q);
  glGenQueries(1, &sample_q);
  int slot = 0;
  int armed = 0;
  bool sample_read = false;
  unsigned long long samples_passed = 0;
  int pixel_r = -1, pixel_g = -1, pixel_b = -1;
  GLenum first_err = 0;
  double gpu_sum = 0;
  int gpu_n = 0;
  double update_sum = 0;
  double frame_sum = 0;
  int frames = 0;
  bool measuring = false;
  double measure_t0 = 0;
  double cpu_t0 = 0;
  const double t_start = qpc_seconds();

  std::printf("READY lang=cpp grid=%d count=%d\n", grid, count);
  std::fflush(stdout);

  while (!g_quit) {
    pump();
    if (g_quit) break;
    const double now = qpc_seconds();
    const double elapsed = now - t_start;
    if (!measuring && elapsed >= kWarmup) {
      measuring = true;
      measure_t0 = qpc_seconds();
      cpu_t0 = process_cpu_seconds();
      gpu_sum = 0;
      gpu_n = 0;
      update_sum = 0;
      frame_sum = 0;
      frames = 0;
    }
    if (measuring && (qpc_seconds() - measure_t0) >= measure_sec) break;

    const double frame_t0 = qpc_seconds();
    const bool record = measuring;
    const float sim_t = static_cast<float>(now - t_start);

    const double up0 = qpc_seconds();
    fill_mats(mats, base, count, sim_t);
    glBindBuffer(GL_ARRAY_BUFFER_, ibo);
    glBufferData(GL_ARRAY_BUFFER_, mat_bytes, nullptr, GL_STREAM_DRAW_);
    glBufferSubData(GL_ARRAY_BUFFER_, 0, mat_bytes, mats);
    const double up1 = qpc_seconds();

    const bool capture = !sample_read && elapsed > 0.35;
    const int qslot = slot % 3;
    if (!capture) glBeginQuery(GL_TIME_ELAPSED_, time_q[qslot]);
    else glBeginQuery(GL_SAMPLES_PASSED_, sample_q);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glBindVertexArray(vao);
    glDrawArraysInstanced(GL_TRIANGLES, 0, 36, count);
    if (capture) {
      glEndQuery(GL_SAMPLES_PASSED_);
      glFinish();
      GLuint64 passed = 0;
      glGetQueryObjectui64v(sample_q, GL_QUERY_RESULT_, &passed);
      samples_passed = passed;
      unsigned char px[4] = {0, 0, 0, 0};
      glReadPixels(vw / 2, vh / 2, 1, 1, GL_RGBA, GL_UNSIGNED_BYTE, px);
      pixel_r = px[0];
      pixel_g = px[1];
      pixel_b = px[2];
      first_err = glGetError();
      sample_read = true;
    } else {
      glEndQuery(GL_TIME_ELAPSED_);
    }
    SwapBuffers(dc);

    if (!capture && armed >= 2) {
      const int prev = (slot + 1) % 3;
      GLuint64 ns = 0;
      glGetQueryObjectui64v(time_q[prev], GL_QUERY_RESULT_, &ns);
      if (record) {
        gpu_sum += static_cast<double>(ns) * 1e-6;
        gpu_n += 1;
      }
    }
    if (!capture) {
      slot += 1;
      if (armed < 3) armed += 1;
    }

    const double frame_t1 = qpc_seconds();
    if (record) {
      update_sum += (up1 - up0) * 1e3;
      frame_sum += (frame_t1 - frame_t0) * 1e3;
      frames += 1;
    }
  }

  const double wall = qpc_seconds() - measure_t0;
  const double cpu = process_cpu_seconds() - cpu_t0;
  const double fps = frames > 0 && wall > 0 ? static_cast<double>(frames) / wall : 0;
  const double cpu_pct = wall > 0 ? (cpu / wall) * 100.0 : 0;
  const double upd = frames > 0 ? update_sum / frames : 0;
  const double frm = frames > 0 ? frame_sum / frames : 0;
  const double gpu = gpu_n > 0 ? gpu_sum / gpu_n : 0;
  std::printf(
      "BENCH lang=cpp grid=%d count=%d width=%d height=%d frames=%d wall_s=%.6f fps=%.2f "
      "cpu_update_ms=%.4f cpu_frame_ms=%.4f gpu_ms=%.4f cpu_process_pct=%.2f samples=%llu "
      "pixel=%d,%d,%d gl_error=%u\n",
      grid, count, vw, vh, frames, wall, fps, upd, frm, gpu, cpu_pct, samples_passed, pixel_r,
      pixel_g, pixel_b, static_cast<unsigned>(first_err));
  std::fflush(stdout);

  _aligned_free(mats);
  _aligned_free(base);
  wglMakeCurrent(nullptr, nullptr);
  wglDeleteContext(rc);
  ReleaseDC(g_hwnd, dc);
  DestroyWindow(g_hwnd);
  return frames > 0 ? 0 : 1;
}
