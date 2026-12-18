#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <GL/gl.h>

#include <locale.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef ptrdiff_t glsizeiptr;
typedef unsigned long long gluint64;

#define GL_COMPILE_STATUS_ 0x8B81
#define GL_LINK_STATUS_ 0x8B82
#define GL_INFO_LOG_LENGTH_ 0x8B84
#define GL_VERTEX_SHADER_ 0x8B31
#define GL_FRAGMENT_SHADER_ 0x8B30
#define GL_ARRAY_BUFFER_ 0x8892
#define GL_STATIC_DRAW_ 0x88E4
#define GL_STREAM_DRAW_ 0x88E0
#define GL_TIME_ELAPSED_ 0x88BF
#define GL_SAMPLES_PASSED_ 0x8914
#define GL_QUERY_RESULT_ 0x8866
#define WGL_CONTEXT_MAJOR_VERSION_ARB_ 0x2091
#define WGL_CONTEXT_MINOR_VERSION_ARB_ 0x2092
#define WGL_CONTEXT_PROFILE_MASK_ARB_ 0x9126
#define WGL_CONTEXT_CORE_PROFILE_BIT_ARB_ 0x00000001

#define GL_FUNC(ret, name, ...)                 \
  typedef ret(APIENTRY *name##_fn)(__VA_ARGS__); \
  static name##_fn name = NULL

GL_FUNC(GLuint, glCreateShader, GLenum);
GL_FUNC(void, glShaderSource, GLuint, GLsizei, const char *const *, const GLint *);
GL_FUNC(void, glCompileShader, GLuint);
GL_FUNC(void, glGetShaderiv, GLuint, GLenum, GLint *);
GL_FUNC(void, glGetShaderInfoLog, GLuint, GLsizei, GLsizei *, char *);
GL_FUNC(void, glDeleteShader, GLuint);
GL_FUNC(GLuint, glCreateProgram);
GL_FUNC(void, glAttachShader, GLuint, GLuint);
GL_FUNC(void, glLinkProgram, GLuint);
GL_FUNC(void, glGetProgramiv, GLuint, GLenum, GLint *);
GL_FUNC(void, glGetProgramInfoLog, GLuint, GLsizei, GLsizei *, char *);
GL_FUNC(void, glUseProgram, GLuint);
GL_FUNC(GLint, glGetUniformLocation, GLuint, const char *);
GL_FUNC(void, glUniformMatrix4fv, GLint, GLsizei, GLboolean, const GLfloat *);
GL_FUNC(void, glGenVertexArrays, GLsizei, GLuint *);
GL_FUNC(void, glBindVertexArray, GLuint);
GL_FUNC(void, glGenBuffers, GLsizei, GLuint *);
GL_FUNC(void, glBindBuffer, GLenum, GLuint);
GL_FUNC(void, glBufferData, GLenum, glsizeiptr, const void *, GLenum);
GL_FUNC(void, glBufferSubData, GLenum, ptrdiff_t, glsizeiptr, const void *);
GL_FUNC(void, glEnableVertexAttribArray, GLuint);
GL_FUNC(void, glVertexAttribPointer, GLuint, GLint, GLenum, GLboolean, GLsizei, const void *);
GL_FUNC(void, glVertexAttribDivisor, GLuint, GLuint);
GL_FUNC(void, glDrawArraysInstanced, GLenum, GLint, GLsizei, GLsizei);
GL_FUNC(void, glGenQueries, GLsizei, GLuint *);
GL_FUNC(void, glBeginQuery, GLenum, GLuint);
GL_FUNC(void, glEndQuery, GLenum);
GL_FUNC(void, glGetQueryObjectui64v, GLuint, GLenum, gluint64 *);

typedef HGLRC(WINAPI *PFNWGLCREATECONTEXTATTRIBSARB)(HDC, HGLRC, const int *);
typedef BOOL(WINAPI *PFNWGLSWAPINTERVALEXT)(int);

static PFNWGLCREATECONTEXTATTRIBSARB wglCreateContextAttribsARB_ = NULL;
static PFNWGLSWAPINTERVALEXT wglSwapIntervalEXT_ = NULL;

static HWND g_hwnd = NULL;
static HDC g_dc = NULL;
static HGLRC g_rc = NULL;
static int g_quit = 0;
static int g_vw = 0;
static int g_vh = 0;
static GLuint g_vao = 0;
static GLuint g_vbo = 0;
static GLuint g_ibo = 0;
static GLuint g_time_q[3] = {0, 0, 0};
static GLuint g_sample_q = 0;
static int g_slot = 0;
static int g_armed = 0;
static int g_capture = 0;
static long long g_samples = 0;
static int g_pr = -1;
static int g_pg = -1;
static int g_pb = -1;
static int g_gl_error = 0;
static double g_qpc_inv = 0.0;

static const char *kVs =
    "#version 450 core\n"
    "layout(location = 0) in vec3 a_pos;\n"
    "layout(location = 1) in vec3 a_nrm;\n"
    "layout(location = 2) in mat4 i_model;\n"
    "uniform mat4 u_vp;\n"
    "out vec3 v_nrm;\n"
    "void main() {\n"
    "    vec4 world = i_model * vec4(a_pos, 1.0);\n"
    "    v_nrm = mat3(i_model) * a_nrm;\n"
    "    gl_Position = u_vp * world;\n"
    "}\n";

static const char *kFs =
    "#version 450 core\n"
    "in vec3 v_nrm;\n"
    "out vec4 o_color;\n"
    "void main() {\n"
    "    vec3 n = normalize(v_nrm);\n"
    "    vec3 l = normalize(vec3(0.35, 0.85, 0.40));\n"
    "    float ndl = max(dot(n, l), 0.12);\n"
    "    vec3 base = vec3(0.82, 0.36, 0.14);\n"
    "    o_color = vec4(base * ndl, 1.0);\n"
    "}\n";

static LRESULT CALLBACK wnd_proc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
  if (msg == WM_CLOSE || (msg == WM_KEYDOWN && wp == VK_ESCAPE)) {
    g_quit = 1;
    return 0;
  }
  if (msg == WM_DESTROY) {
    PostQuitMessage(0);
    return 0;
  }
  return DefWindowProcW(hwnd, msg, wp, lp);
}

static void *load_gl(const char *name) {
  void *p = (void *)wglGetProcAddress(name);
  if (!p || p == (void *)1 || p == (void *)2 || p == (void *)3 || p == (void *)-1) {
    HMODULE lib = GetModuleHandleW(L"opengl32.dll");
    p = (void *)GetProcAddress(lib, name);
  }
  return p;
}

#define LOAD(name)                                           \
  do {                                                       \
    name = (name##_fn)load_gl(#name);                        \
    if (!name) {                                             \
      fprintf(stderr, "error: missing GL entry %s\n", #name); \
      return 0;                                              \
    }                                                        \
  } while (0)

static int load_gl_funcs(void) {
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
  LOAD(glGetQueryObjectui64v);
  wglCreateContextAttribsARB_ = (PFNWGLCREATECONTEXTATTRIBSARB)load_gl("wglCreateContextAttribsARB");
  wglSwapIntervalEXT_ = (PFNWGLSWAPINTERVALEXT)load_gl("wglSwapIntervalEXT");
  if (!wglCreateContextAttribsARB_ || !wglSwapIntervalEXT_) {
    fprintf(stderr, "error: missing WGL entry\n");
    return 0;
  }
  return 1;
}

static void disable_quick_edit(void) {
  HANDLE in = GetStdHandle(STD_INPUT_HANDLE);
  DWORD mode = 0;
  if (in != INVALID_HANDLE_VALUE && GetConsoleMode(in, &mode)) {
    SetConsoleMode(in, (mode | ENABLE_EXTENDED_FLAGS) & ~ENABLE_QUICK_EDIT_MODE);
  }
}

static void push_face(float *v, int *n, float nx, float ny, float nz,
                      float x0, float y0, float z0, float x1, float y1, float z1,
                      float x2, float y2, float z2, float x3, float y3, float z3) {
  float p[4][3];
  int idx[6] = {0, 1, 2, 0, 2, 3};
  int k;
  p[0][0] = x0;
  p[0][1] = y0;
  p[0][2] = z0;
  p[1][0] = x1;
  p[1][1] = y1;
  p[1][2] = z1;
  p[2][0] = x2;
  p[2][1] = y2;
  p[2][2] = z2;
  p[3][0] = x3;
  p[3][1] = y3;
  p[3][2] = z3;
  for (k = 0; k < 6; ++k) {
    float *c = p[idx[k]];
    v[(*n)++] = c[0];
    v[(*n)++] = c[1];
    v[(*n)++] = c[2];
    v[(*n)++] = nx;
    v[(*n)++] = ny;
    v[(*n)++] = nz;
  }
}

static void look_at(float *m, float ex, float ey, float ez, float tx, float ty, float tz) {
  float fx = tx - ex, fy = ty - ey, fz = tz - ez;
  float fl = sqrtf(fx * fx + fy * fy + fz * fz);
  float ux = 0.0f, uy = 1.0f, uz = 0.0f;
  float sx, sy, sz, sl;
  fx /= fl;
  fy /= fl;
  fz /= fl;
  sx = fy * uz - fz * uy;
  sy = fz * ux - fx * uz;
  sz = fx * uy - fy * ux;
  sl = sqrtf(sx * sx + sy * sy + sz * sz);
  sx /= sl;
  sy /= sl;
  sz /= sl;
  ux = sy * fz - sz * fy;
  uy = sz * fx - sx * fz;
  uz = sx * fy - sy * fx;
  memset(m, 0, 16 * sizeof(float));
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

static void perspective(float *m, float fovy_deg, float aspect, float n, float f) {
  float t = tanf(fovy_deg * 3.14159265358979323846f / 360.0f);
  memset(m, 0, 16 * sizeof(float));
  m[0] = 1.0f / (aspect * t);
  m[5] = 1.0f / t;
  m[10] = -(f + n) / (f - n);
  m[11] = -1.0f;
  m[14] = -(2.0f * f * n) / (f - n);
}

static void mul_mat(float *o, const float *a, const float *b) {
  int c, r;
  for (c = 0; c < 4; ++c) {
    for (r = 0; r < 4; ++r) {
      o[c * 4 + r] = a[r] * b[c * 4 + 0] + a[4 + r] * b[c * 4 + 1] + a[8 + r] * b[c * 4 + 2] +
                     a[12 + r] * b[c * 4 + 3];
    }
  }
}

static int compile_shader(GLenum type, const char *src, GLuint *out) {
  GLuint sh = glCreateShader(type);
  GLint ok = 0;
  glShaderSource(sh, 1, &src, NULL);
  glCompileShader(sh);
  glGetShaderiv(sh, GL_COMPILE_STATUS_, &ok);
  if (!ok) {
    char log[2048];
    glGetShaderInfoLog(sh, (GLsizei)sizeof(log), NULL, log);
    fprintf(stderr, "shader: %s\n", log);
    return 0;
  }
  *out = sh;
  return 1;
}

static HGLRC create_context(HDC dc) {
  PIXELFORMATDESCRIPTOR pfd;
  int fmt;
  HGLRC legacy;
  HGLRC core;
  int attrs[7];
  memset(&pfd, 0, sizeof(pfd));
  pfd.nSize = sizeof(pfd);
  pfd.nVersion = 1;
  pfd.dwFlags = PFD_DRAW_TO_WINDOW | PFD_SUPPORT_OPENGL | PFD_DOUBLEBUFFER;
  pfd.iPixelType = PFD_TYPE_RGBA;
  pfd.cColorBits = 32;
  pfd.cDepthBits = 24;
  pfd.cStencilBits = 8;
  pfd.iLayerType = PFD_MAIN_PLANE;
  fmt = ChoosePixelFormat(dc, &pfd);
  if (!fmt || !SetPixelFormat(dc, fmt, &pfd)) {
    fprintf(stderr, "error: SetPixelFormat\n");
    return NULL;
  }
  legacy = wglCreateContext(dc);
  if (!legacy || !wglMakeCurrent(dc, legacy)) {
    fprintf(stderr, "error: legacy context\n");
    if (legacy) wglDeleteContext(legacy);
    return NULL;
  }
  if (!load_gl_funcs()) {
    wglMakeCurrent(NULL, NULL);
    wglDeleteContext(legacy);
    return NULL;
  }
  attrs[0] = WGL_CONTEXT_MAJOR_VERSION_ARB_;
  attrs[1] = 4;
  attrs[2] = WGL_CONTEXT_MINOR_VERSION_ARB_;
  attrs[3] = 5;
  attrs[4] = WGL_CONTEXT_PROFILE_MASK_ARB_;
  attrs[5] = WGL_CONTEXT_CORE_PROFILE_BIT_ARB_;
  attrs[6] = 0;
  core = wglCreateContextAttribsARB_(dc, NULL, attrs);
  wglMakeCurrent(NULL, NULL);
  wglDeleteContext(legacy);
  if (!core || !wglMakeCurrent(dc, core)) {
    fprintf(stderr, "error: OpenGL 4.5 context\n");
    if (core) wglDeleteContext(core);
    return NULL;
  }
  wglSwapIntervalEXT_(0);
  return core;
}

void plat_shutdown(void) {
  if (g_rc) {
    wglMakeCurrent(NULL, NULL);
    wglDeleteContext(g_rc);
    g_rc = NULL;
  }
  if (g_hwnd && g_dc) {
    ReleaseDC(g_hwnd, g_dc);
    g_dc = NULL;
  }
  if (g_hwnd) {
    DestroyWindow(g_hwnd);
    g_hwnd = NULL;
  }
}

int plat_init(int grid, const char *title) {
  HINSTANCE inst;
  WNDCLASSW wc;
  RECT rect;
  DWORD style;
  wchar_t wtitle[256];
  int count;
  float cube[36 * 6];
  int vn = 0;
  GLuint vs = 0, fs = 0, prog = 0;
  GLint linked = 0;
  GLint loc_vp;
  glsizeiptr mat_bytes;
  int col;
  float origin, extent, aspect;
  float view[16], proj[16], vp[16];
  RECT client;

  disable_quick_edit();
  setlocale(LC_NUMERIC, "C");
  if (grid < 1) {
    fprintf(stderr, "error: grid\n");
    return 0;
  }

  inst = GetModuleHandleW(NULL);
  memset(&wc, 0, sizeof(wc));
  wc.lpfnWndProc = wnd_proc;
  wc.hInstance = inst;
  wc.lpszClassName = L"CubeBenchGoose";
  wc.hCursor = LoadCursorW(NULL, IDC_ARROW);
  wc.style = CS_OWNDC;
  if (!RegisterClassW(&wc) && GetLastError() != ERROR_CLASS_ALREADY_EXISTS) {
    fprintf(stderr, "error: RegisterClass\n");
    return 0;
  }

  wtitle[0] = 0;
  if (!title || !MultiByteToWideChar(CP_UTF8, 0, title, -1, wtitle, 256)) {
    fprintf(stderr, "error: title\n");
    return 0;
  }

  rect.left = 0;
  rect.top = 0;
  rect.right = 1280;
  rect.bottom = 720;
  style = WS_OVERLAPPEDWINDOW | WS_VISIBLE;
  AdjustWindowRect(&rect, style, FALSE);
  g_hwnd = CreateWindowExW(0, L"CubeBenchGoose", wtitle, style, CW_USEDEFAULT, CW_USEDEFAULT,
                           rect.right - rect.left, rect.bottom - rect.top, NULL, NULL, inst, NULL);
  if (!g_hwnd) {
    fprintf(stderr, "error: CreateWindow\n");
    return 0;
  }
  g_dc = GetDC(g_hwnd);
  g_rc = create_context(g_dc);
  if (!g_rc) {
    plat_shutdown();
    return 0;
  }

  GetClientRect(g_hwnd, &client);
  g_vw = client.right - client.left;
  g_vh = client.bottom - client.top;

  if (!compile_shader(GL_VERTEX_SHADER_, kVs, &vs) || !compile_shader(GL_FRAGMENT_SHADER_, kFs, &fs)) {
    plat_shutdown();
    return 0;
  }
  prog = glCreateProgram();
  glAttachShader(prog, vs);
  glAttachShader(prog, fs);
  glLinkProgram(prog);
  glGetProgramiv(prog, GL_LINK_STATUS_, &linked);
  if (!linked) {
    char log[2048];
    glGetProgramInfoLog(prog, (GLsizei)sizeof(log), NULL, log);
    fprintf(stderr, "link: %s\n", log);
    plat_shutdown();
    return 0;
  }
  glDeleteShader(vs);
  glDeleteShader(fs);
  glUseProgram(prog);
  loc_vp = glGetUniformLocation(prog, "u_vp");
  if (loc_vp < 0) {
    fprintf(stderr, "error: u_vp\n");
    plat_shutdown();
    return 0;
  }

  push_face(cube, &vn, 0, 0, 1, -0.5f, -0.5f, 0.5f, 0.5f, -0.5f, 0.5f, 0.5f, 0.5f, 0.5f, -0.5f, 0.5f, 0.5f);
  push_face(cube, &vn, 0, 0, -1, 0.5f, -0.5f, -0.5f, -0.5f, -0.5f, -0.5f, -0.5f, 0.5f, -0.5f, 0.5f, 0.5f, -0.5f);
  push_face(cube, &vn, 0, 1, 0, -0.5f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f, -0.5f, -0.5f, 0.5f, -0.5f);
  push_face(cube, &vn, 0, -1, 0, -0.5f, -0.5f, -0.5f, 0.5f, -0.5f, -0.5f, 0.5f, -0.5f, 0.5f, -0.5f, -0.5f, 0.5f);
  push_face(cube, &vn, 1, 0, 0, 0.5f, -0.5f, 0.5f, 0.5f, -0.5f, -0.5f, 0.5f, 0.5f, -0.5f, 0.5f, 0.5f, 0.5f);
  push_face(cube, &vn, -1, 0, 0, -0.5f, -0.5f, -0.5f, -0.5f, -0.5f, 0.5f, -0.5f, 0.5f, 0.5f, -0.5f, 0.5f, -0.5f);

  glGenVertexArrays(1, &g_vao);
  glBindVertexArray(g_vao);
  glGenBuffers(1, &g_vbo);
  glBindBuffer(GL_ARRAY_BUFFER_, g_vbo);
  glBufferData(GL_ARRAY_BUFFER_, (glsizeiptr)sizeof(cube), cube, GL_STATIC_DRAW_);
  glEnableVertexAttribArray(0);
  glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 24, (void *)0);
  glEnableVertexAttribArray(1);
  glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 24, (void *)(uintptr_t)12);

  count = grid * grid * grid;
  mat_bytes = (glsizeiptr)count * 16 * (glsizeiptr)sizeof(float);
  glGenBuffers(1, &g_ibo);
  glBindBuffer(GL_ARRAY_BUFFER_, g_ibo);
  glBufferData(GL_ARRAY_BUFFER_, mat_bytes, NULL, GL_STREAM_DRAW_);
  for (col = 0; col < 4; ++col) {
    GLuint loc = (GLuint)(2 + col);
    glEnableVertexAttribArray(loc);
    glVertexAttribPointer(loc, 4, GL_FLOAT, GL_FALSE, 64, (void *)(uintptr_t)(col * 16));
    glVertexAttribDivisor(loc, 1);
  }

  origin = ((float)grid - 1.0f) * 0.5f;
  extent = origin * 1.25f;
  look_at(view, extent * 0.35f, extent * 0.85f, extent * 1.85f, 0, 0, 0);
  aspect = g_vh > 0 ? (float)g_vw / (float)g_vh : 1.0f;
  perspective(proj, 50.0f, aspect, 0.05f, extent * 8.0f + 50.0f);
  mul_mat(vp, proj, view);

  glEnable(GL_DEPTH_TEST);
  glDepthFunc(GL_LESS);
  glEnable(GL_CULL_FACE);
  glCullFace(GL_BACK);
  glFrontFace(GL_CCW);
  glViewport(0, 0, g_vw, g_vh);
  glClearColor(0.05f, 0.06f, 0.08f, 1.0f);
  glUniformMatrix4fv(loc_vp, 1, GL_FALSE, vp);

  glGenQueries(3, g_time_q);
  glGenQueries(1, &g_sample_q);
  return 1;
}

int plat_pump(void) {
  MSG msg;
  while (PeekMessageW(&msg, NULL, 0, 0, PM_REMOVE)) {
    if (msg.message == WM_QUIT) g_quit = 1;
    TranslateMessage(&msg);
    DispatchMessageW(&msg);
  }
  return g_quit ? 0 : 1;
}

int plat_client_width(void) { return g_vw; }
int plat_client_height(void) { return g_vh; }

void plat_upload(const float *first_float, int byte_count) {
  glBindBuffer(GL_ARRAY_BUFFER_, g_ibo);
  glBufferData(GL_ARRAY_BUFFER_, (glsizeiptr)byte_count, NULL, GL_STREAM_DRAW_);
  glBufferSubData(GL_ARRAY_BUFFER_, 0, (glsizeiptr)byte_count, first_float);
}

void plat_draw(int instance_count, int capture) {
  g_capture = capture;
  if (!capture) glBeginQuery(GL_TIME_ELAPSED_, g_time_q[g_slot % 3]);
  else glBeginQuery(GL_SAMPLES_PASSED_, g_sample_q);
  glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
  glBindVertexArray(g_vao);
  glDrawArraysInstanced(GL_TRIANGLES, 0, 36, instance_count);
  if (capture) {
    unsigned char px[4] = {0, 0, 0, 0};
    gluint64 passed = 0;
    glEndQuery(GL_SAMPLES_PASSED_);
    glFinish();
    glGetQueryObjectui64v(g_sample_q, GL_QUERY_RESULT_, &passed);
    g_samples = (long long)passed;
    glReadPixels(g_vw / 2, g_vh / 2, 1, 1, GL_RGBA, GL_UNSIGNED_BYTE, px);
    g_pr = px[0];
    g_pg = px[1];
    g_pb = px[2];
    g_gl_error = (int)glGetError();
  } else {
    glEndQuery(GL_TIME_ELAPSED_);
  }
}

void plat_swap(void) { SwapBuffers(g_dc); }

long long plat_last_gpu_ns(void) {
  long long out = -1;
  if (!g_capture && g_armed >= 2) {
    int prev = (g_slot + 1) % 3;
    gluint64 ns = 0;
    glGetQueryObjectui64v(g_time_q[prev], GL_QUERY_RESULT_, &ns);
    out = (long long)ns;
  }
  if (!g_capture) {
    g_slot += 1;
    if (g_armed < 3) g_armed += 1;
  }
  return out;
}

long long plat_samples(void) { return g_samples; }
int plat_pixel_r(void) { return g_pr; }
int plat_pixel_g(void) { return g_pg; }
int plat_pixel_b(void) { return g_pb; }
int plat_gl_error(void) { return g_gl_error; }

double plat_now(void) {
  LARGE_INTEGER c;
  if (g_qpc_inv == 0.0) {
    LARGE_INTEGER f;
    QueryPerformanceFrequency(&f);
    g_qpc_inv = 1.0 / (double)f.QuadPart;
  }
  QueryPerformanceCounter(&c);
  return (double)c.QuadPart * g_qpc_inv;
}

double plat_process_cpu(void) {
  FILETIME c, e, k, u;
  unsigned long long kt, ut;
  if (!GetProcessTimes(GetCurrentProcess(), &c, &e, &k, &u)) return 0.0;
  kt = ((unsigned long long)k.dwHighDateTime << 32) | k.dwLowDateTime;
  ut = ((unsigned long long)u.dwHighDateTime << 32) | u.dwLowDateTime;
  return (double)(kt + ut) * 1e-7;
}

void plat_print_ready(int grid, int count) {
  printf("READY lang=goose grid=%d count=%d\n", grid, count);
  fflush(stdout);
}

void plat_print_check(const char *tag, const float *m) {
  int i;
  printf("CHECK %s", tag);
  for (i = 0; i < 16; ++i) printf(" %.8f", (double)m[i]);
  printf("\n");
  fflush(stdout);
}

void plat_print_bench(int grid, int count, int width, int height, int frames, double wall, double fps,
                      double cpu_update_ms, double cpu_frame_ms, double gpu_ms, double cpu_process_pct,
                      long long samples, int pr, int pg, int pb, int gl_error) {
  printf(
      "BENCH lang=goose grid=%d count=%d width=%d height=%d frames=%d wall_s=%.6f fps=%.2f "
      "cpu_update_ms=%.4f cpu_frame_ms=%.4f gpu_ms=%.4f cpu_process_pct=%.2f samples=%llu "
      "pixel=%d,%d,%d gl_error=%u\n",
      grid, count, width, height, frames, wall, fps, cpu_update_ms, cpu_frame_ms, gpu_ms, cpu_process_pct,
      (unsigned long long)samples, pr, pg, pb, (unsigned)gl_error);
  fflush(stdout);
}

#ifdef __cplusplus
}
#endif
