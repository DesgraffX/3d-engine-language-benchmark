/* WebGL2 port of the native cube platform. Same mesh, camera, and upload
   pattern. Timer queries exist only when the browser exposes
   EXT_disjoint_timer_query_webgl2; otherwise gpu time stays unavailable
   and the center pixel is still read. */
#include "platform_wasm.h"

#include <GLES3/gl3.h>
#include <emscripten/emscripten.h>
#include <emscripten/html5.h>
#include <emscripten/html5_webgl.h>

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define GL_TIME_ELAPSED_EXT 0x88BF
#define GL_GPU_DISJOINT_EXT 0x8FBB
#define GL_QUERY_RESULT_AVAILABLE_ 0x8867
#define GL_QUERY_RESULT_ 0x8866

static EMSCRIPTEN_WEBGL_CONTEXT_HANDLE g_ctx = 0;
static int g_vw = 1280;
static int g_vh = 720;
static GLuint g_prog = 0;
static GLuint g_vao = 0;
static GLuint g_vbo = 0;
static GLuint g_ibo = 0;
static GLuint g_time_q[3];
static int g_slot = 0;
static int g_armed = 0;
static int g_capture = 0;
static int g_timers = 0;
static int g_query_ok = 0;

/* GPU_DISJOINT_EXT is a boolean. glGetIntegerv records INVALID_ENUM for it. */
EM_JS(int, wasm_gpu_disjoint, (void), {
  var ctx = (typeof GL !== "undefined" && GL.currentContext) ? GL.currentContext.GLctx : null;
  if (!ctx) return 1;
  var v = ctx.getParameter(0x8FBB);
  ctx.getError();
  if (v === true || v === 1) return 1;
  if (v === false || v === 0) return 0;
  return 1;
});
static long long g_samples = 0;
static int g_pr = -1, g_pg = -1, g_pb = -1, g_gl_error = 0;

static void die_msg(const char *msg) {
  fprintf(stderr, "error: %s\n", msg);
  fflush(stderr);
}

static void push_face(float *v, int *n, float nx, float ny, float nz, float x0, float y0,
                      float z0, float x1, float y1, float z1, float x2, float y2, float z2,
                      float x3, float y3, float z3) {
  const float p[4][3] = {{x0, y0, z0}, {x1, y1, z1}, {x2, y2, z2}, {x3, y3, z3}};
  const int idx[6] = {0, 1, 2, 0, 2, 3};
  int k;
  for (k = 0; k < 6; ++k) {
    const float *c = p[idx[k]];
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
  float sx, sy, sz, sl, ux, uy, uz;
  fx /= fl;
  fy /= fl;
  fz /= fl;
  sx = fy * 0.0f - fz * 1.0f;
  sy = fz * 0.0f - fx * 0.0f;
  sz = fx * 1.0f - fy * 0.0f;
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
  const float t = tanf(fovy_deg * 3.14159265358979323846f / 360.0f);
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

static GLuint compile_shader(GLenum type, const char *src) {
  GLuint sh = glCreateShader(type);
  GLint ok = 0;
  glShaderSource(sh, 1, &src, NULL);
  glCompileShader(sh);
  glGetShaderiv(sh, GL_COMPILE_STATUS, &ok);
  if (!ok) {
    char log[2048];
    glGetShaderInfoLog(sh, (GLsizei)sizeof(log), NULL, log);
    fprintf(stderr, "shader: %s\n", log);
    return 0;
  }
  return sh;
}

static const char *kVs =
    "#version 300 es\n"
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
    "#version 300 es\n"
    "precision highp float;\n"
    "in vec3 v_nrm;\n"
    "out vec4 o_color;\n"
    "void main() {\n"
    "    vec3 n = normalize(v_nrm);\n"
    "    vec3 l = normalize(vec3(0.35, 0.85, 0.40));\n"
    "    float ndl = max(dot(n, l), 0.12);\n"
    "    vec3 base = vec3(0.82, 0.36, 0.14);\n"
    "    o_color = vec4(base * ndl, 1.0);\n"
    "}\n";

static void print_renderer(void) {
  EM_ASM({
    var ext = GLctx.getExtension('WEBGL_debug_renderer_info');
    var name = ext ? GLctx.getParameter(ext.UNMASKED_RENDERER_WEBGL) : 'unknown';
    out('GPU ' + name);
  });
}

int plat_init(int grid, const char *title) {
  EmscriptenWebGLContextAttributes attr;
  GLuint vs, fs;
  GLint linked = 0;
  GLint loc_vp;
  float cube[36 * 6];
  int vn = 0;
  int col;
  float origin, extent, aspect;
  float view[16], proj[16], vp[16];
  (void)title;
  emscripten_webgl_init_context_attributes(&attr);
  attr.majorVersion = 2;
  attr.minorVersion = 0;
  attr.antialias = EM_FALSE;
  attr.depth = EM_TRUE;
  attr.stencil = EM_FALSE;
  attr.alpha = EM_TRUE;
  attr.premultipliedAlpha = EM_TRUE;
  attr.preserveDrawingBuffer = EM_TRUE;
  attr.powerPreference = EM_WEBGL_POWER_PREFERENCE_HIGH_PERFORMANCE;
  attr.failIfMajorPerformanceCaveat = EM_TRUE;
  emscripten_set_canvas_element_size("#canvas", g_vw, g_vh);
  g_ctx = emscripten_webgl_create_context("#canvas", &attr);
  if (!g_ctx) {
    die_msg("WebGL2 context");
    return 0;
  }
  emscripten_webgl_make_context_current(g_ctx);
  print_renderer();
  if (emscripten_webgl_enable_extension(g_ctx, "EXT_disjoint_timer_query_webgl2") ==
      EMSCRIPTEN_RESULT_SUCCESS) {
    g_timers = 1;
    glGenQueries(3, g_time_q);
    printf("GPU_TIMER yes\n");
  } else {
    g_timers = 0;
    printf("GPU_TIMER no\n");
  }
  fflush(stdout);

  vs = compile_shader(GL_VERTEX_SHADER, kVs);
  fs = compile_shader(GL_FRAGMENT_SHADER, kFs);
  if (!vs || !fs) return 0;
  g_prog = glCreateProgram();
  glAttachShader(g_prog, vs);
  glAttachShader(g_prog, fs);
  glLinkProgram(g_prog);
  glGetProgramiv(g_prog, GL_LINK_STATUS, &linked);
  if (!linked) {
    char log[2048];
    glGetProgramInfoLog(g_prog, (GLsizei)sizeof(log), NULL, log);
    fprintf(stderr, "link: %s\n", log);
    return 0;
  }
  glDeleteShader(vs);
  glDeleteShader(fs);
  glUseProgram(g_prog);
  loc_vp = glGetUniformLocation(g_prog, "u_vp");

  push_face(cube, &vn, 0, 0, 1, -0.5f, -0.5f, 0.5f, 0.5f, -0.5f, 0.5f, 0.5f, 0.5f, 0.5f, -0.5f,
            0.5f, 0.5f);
  push_face(cube, &vn, 0, 0, -1, 0.5f, -0.5f, -0.5f, -0.5f, -0.5f, -0.5f, -0.5f, 0.5f, -0.5f, 0.5f,
            0.5f, -0.5f);
  push_face(cube, &vn, 0, 1, 0, -0.5f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f, -0.5f, -0.5f, 0.5f,
            -0.5f);
  push_face(cube, &vn, 0, -1, 0, -0.5f, -0.5f, -0.5f, 0.5f, -0.5f, -0.5f, 0.5f, -0.5f, 0.5f, -0.5f,
            -0.5f, 0.5f);
  push_face(cube, &vn, 1, 0, 0, 0.5f, -0.5f, 0.5f, 0.5f, -0.5f, -0.5f, 0.5f, 0.5f, -0.5f, 0.5f,
            0.5f, 0.5f);
  push_face(cube, &vn, -1, 0, 0, -0.5f, -0.5f, -0.5f, -0.5f, -0.5f, 0.5f, -0.5f, 0.5f, 0.5f, -0.5f,
            0.5f, -0.5f);

  glGenVertexArrays(1, &g_vao);
  glBindVertexArray(g_vao);
  glGenBuffers(1, &g_vbo);
  glBindBuffer(GL_ARRAY_BUFFER, g_vbo);
  glBufferData(GL_ARRAY_BUFFER, (GLsizeiptr)sizeof(cube), cube, GL_STATIC_DRAW);
  glEnableVertexAttribArray(0);
  glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 24, (void *)0);
  glEnableVertexAttribArray(1);
  glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 24, (void *)12);

  glGenBuffers(1, &g_ibo);
  glBindBuffer(GL_ARRAY_BUFFER, g_ibo);
  glBufferData(GL_ARRAY_BUFFER, 64, NULL, GL_STREAM_DRAW);
  for (col = 0; col < 4; ++col) {
    GLuint loc = (GLuint)(2 + col);
    glEnableVertexAttribArray(loc);
    glVertexAttribPointer(loc, 4, GL_FLOAT, GL_FALSE, 64, (void *)(uintptr_t)(col * 16));
    glVertexAttribDivisor(loc, 1);
  }

  origin = ((float)grid - 1.0f) * 0.5f;
  extent = origin * 1.25f;
  aspect = g_vh > 0 ? (float)g_vw / (float)g_vh : 1.0f;
  look_at(view, extent * 0.35f, extent * 0.85f, extent * 1.85f, 0, 0, 0);
  perspective(proj, 50.0f, aspect, 0.05f, extent * 8.0f + 50.0f);
  mul_mat(vp, proj, view);
  glUniformMatrix4fv(loc_vp, 1, GL_FALSE, vp);

  glEnable(GL_DEPTH_TEST);
  glDepthFunc(GL_LESS);
  glEnable(GL_CULL_FACE);
  glCullFace(GL_BACK);
  glFrontFace(GL_CCW);
  glViewport(0, 0, g_vw, g_vh);
  glClearColor(0.05f, 0.06f, 0.08f, 1.0f);
  while (glGetError() != GL_NO_ERROR) {
  }
  return 1;
}

int plat_pump(void) { return 1; }
int plat_client_width(void) { return g_vw; }
int plat_client_height(void) { return g_vh; }

void plat_upload(const float *first_float, int byte_count) {
  glBindBuffer(GL_ARRAY_BUFFER, g_ibo);
  glBufferData(GL_ARRAY_BUFFER, (GLsizeiptr)byte_count, NULL, GL_STREAM_DRAW);
  glBufferSubData(GL_ARRAY_BUFFER, 0, (GLsizeiptr)byte_count, first_float);
}

void plat_draw(int instance_count, int capture) {
  g_capture = capture;
  if (!capture && g_timers) {
    glBeginQuery(GL_TIME_ELAPSED_EXT, g_time_q[g_slot % 3]);
    if (!g_query_ok) {
      unsigned int err = (unsigned int)glGetError();
      if (err != 0) {
        g_timers = 0;
        printf("GPU_TIMER rejected %u\n", err);
        fflush(stdout);
      } else {
        g_query_ok = 1;
      }
    }
  }
  glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
  glBindVertexArray(g_vao);
  glDrawArraysInstanced(GL_TRIANGLES, 0, 36, instance_count);
  if (capture) {
    unsigned char px[4] = {0, 0, 0, 0};
    if (g_timers) {
      /* A timer query must not be nested. This frame has none. */
    }
    glFinish();
    glReadPixels(g_vw / 2, g_vh / 2, 1, 1, GL_RGBA, GL_UNSIGNED_BYTE, px);
    g_pr = px[0];
    g_pg = px[1];
    g_pb = px[2];
    g_gl_error = (int)glGetError();
    g_samples = 0;
  } else if (g_timers) {
    glEndQuery(GL_TIME_ELAPSED_EXT);
  }
}

void plat_swap(void) { glFlush(); }

long long plat_last_gpu_ns(void) {
  long long out = -1;
  if (!g_capture && g_timers && g_armed >= 2) {
    int prev = (g_slot + 1) % 3;
    GLuint available = 0;
    GLint disjoint = 0;
    glGetQueryObjectuiv(g_time_q[prev], GL_QUERY_RESULT_AVAILABLE_, &available);
    disjoint = wasm_gpu_disjoint();
    if (available && !disjoint) {
      GLuint ns32 = 0;
      glGetQueryObjectuiv(g_time_q[prev], GL_QUERY_RESULT_, &ns32);
      out = (long long)ns32;
    }
  }
  if (!g_capture && g_timers) {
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

double plat_now(void) { return emscripten_get_now() * 1e-3; }

double plat_process_cpu(void) { return (double)clock() / (double)CLOCKS_PER_SEC; }

void plat_shutdown(void) {
  if (g_ctx) {
    emscripten_webgl_destroy_context(g_ctx);
    g_ctx = 0;
  }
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
      grid, count, width, height, frames, wall, fps, cpu_update_ms, cpu_frame_ms, gpu_ms,
      cpu_process_pct, (unsigned long long)samples, pr, pg, pb, (unsigned)gl_error);
  fflush(stdout);
}
