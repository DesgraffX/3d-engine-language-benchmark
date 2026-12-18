/* Browser stand-in for the Win32/OpenGL platform. The three languages keep
   their own matrix loops and call these the same way the native Goose
   bench calls platform.c. */
#ifndef PLATFORM_WASM_H
#define PLATFORM_WASM_H

#ifdef __cplusplus
extern "C" {
#endif

int plat_init(int grid, const char *title);
int plat_pump(void);
int plat_client_width(void);
int plat_client_height(void);
void plat_upload(const float *first_float, int byte_count);
void plat_draw(int instance_count, int capture);
void plat_swap(void);
long long plat_last_gpu_ns(void);
long long plat_samples(void);
int plat_pixel_r(void);
int plat_pixel_g(void);
int plat_pixel_b(void);
int plat_gl_error(void);
double plat_now(void);
double plat_process_cpu(void);
void plat_shutdown(void);
void plat_print_ready(int grid, int count);
void plat_print_check(const char *tag, const float *m);
void plat_print_bench(int grid, int count, int width, int height, int frames, double wall,
                      double fps, double cpu_update_ms, double cpu_frame_ms, double gpu_ms,
                      double cpu_process_pct, long long samples, int pr, int pg, int pb,
                      int gl_error);

#ifdef __cplusplus
}
#endif

#endif
