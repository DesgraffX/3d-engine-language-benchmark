// WASM port of the C++ cube bench. The fill is the native fill_mats.
// The window and WebGL live in platform_wasm.c.

#include "platform_wasm.h"

#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>

static constexpr float kSpacing = 1.25f;
static constexpr float kScale = 0.45f;
static constexpr double kWarmup = 2.0;

struct Base {
  float x, y, z, spin, phase;
};

static void fill_mats(float* __restrict mats, const Base* __restrict base, int count, float time) {
  for (int i = 0; i < count; ++i) {
    const float ay = time * base[i].spin + base[i].phase;
    const float ax = ay * 0.73f;
    const float cy = std::cos(ay);
    const float sy = std::sin(ay);
    const float cx = std::cos(ax);
    const float sx = std::sin(ax);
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

static void* align_alloc(size_t bytes) {
  const size_t align = 64;
  const size_t n = (bytes + align - 1) & ~(align - 1);
  return std::aligned_alloc(align, n);
}

int main(int argc, char** argv) {
  int grid = 64;
  double measure_sec = 10.0;
  if (argc >= 2) grid = std::atoi(argv[1]);
  if (argc >= 3) measure_sec = std::atof(argv[2]);
  if (grid < 1) grid = 1;
  if (grid > 128) grid = 128;
  if (measure_sec < 0.5) measure_sec = 0.5;

  const int count = grid * grid * grid;
  if (!plat_init(grid, "3D bench cpp wasm")) return 1;

  auto* base = static_cast<Base*>(align_alloc(sizeof(Base) * static_cast<size_t>(count)));
  auto* mats = static_cast<float*>(align_alloc(sizeof(float) * 16u * static_cast<size_t>(count)));
  if (!base || !mats) {
    std::fprintf(stderr, "error: alloc\n");
    return 1;
  }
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

  fill_mats(mats, base, count, 1.0f);
  plat_print_check("i0", mats);
  if (count > 1) plat_print_check("i1", mats + 16);
  std::printf("READY lang=cpp grid=%d count=%d\n", grid, count);
  std::fflush(stdout);

  const double t_start = plat_now();
  bool measuring = false;
  double measure_t0 = 0;
  double cpu_t0 = 0;
  double gpu_sum = 0;
  int gpu_n = 0;
  double update_sum = 0;
  double frame_sum = 0;
  int frames = 0;
  bool sample_read = false;

  while (plat_pump()) {
    const double now = plat_now();
    const double elapsed = now - t_start;
    if (!measuring && elapsed >= kWarmup) {
      measuring = true;
      measure_t0 = plat_now();
      cpu_t0 = plat_process_cpu();
      gpu_sum = 0;
      gpu_n = 0;
      update_sum = 0;
      frame_sum = 0;
      frames = 0;
    }
    if (measuring && (plat_now() - measure_t0) >= measure_sec) break;

    const double frame_t0 = plat_now();
    const bool record = measuring;
    const float sim_t = static_cast<float>(now - t_start);
    const double up0 = plat_now();
    fill_mats(mats, base, count, sim_t);
    plat_upload(mats, count * 64);
    const double up1 = plat_now();
    const int capture = !sample_read && elapsed > 0.35 ? 1 : 0;
    if (capture) sample_read = true;
    plat_draw(count, capture);
    plat_swap();
    const long long gpu_ns = plat_last_gpu_ns();
    if (record && gpu_ns >= 0) {
      gpu_sum += static_cast<double>(gpu_ns) * 1e-6;
      gpu_n += 1;
    }
    const double frame_t1 = plat_now();
    if (record) {
      update_sum += (up1 - up0) * 1e3;
      frame_sum += (frame_t1 - frame_t0) * 1e3;
      frames += 1;
    }
  }

  const double wall = plat_now() - measure_t0;
  const double cpu = plat_process_cpu() - cpu_t0;
  const double fps = frames > 0 && wall > 0 ? static_cast<double>(frames) / wall : 0;
  const double cpu_pct = wall > 0 ? (cpu / wall) * 100.0 : 0;
  const double upd = frames > 0 ? update_sum / frames : 0;
  const double frm = frames > 0 ? frame_sum / frames : 0;
  const double gpu = gpu_n > 0 ? gpu_sum / gpu_n : 0;
  std::printf(
      "BENCH lang=cpp grid=%d count=%d width=%d height=%d frames=%d wall_s=%.6f fps=%.2f "
      "cpu_update_ms=%.4f cpu_frame_ms=%.4f gpu_ms=%.4f cpu_process_pct=%.2f samples=%lld "
      "pixel=%d,%d,%d gl_error=%d\n",
      grid, count, plat_client_width(), plat_client_height(), frames, wall, fps, upd, frm, gpu,
      cpu_pct, static_cast<long long>(plat_samples()), plat_pixel_r(), plat_pixel_g(),
      plat_pixel_b(), plat_gl_error());
  std::fflush(stdout);
  std::free(mats);
  std::free(base);
  plat_shutdown();
  return frames > 0 ? 0 : 1;
}
