# 3D bench (Goose)

Instanced spinning-cube OpenGL stress test. The scene matches the C++ game: window client 1280x720, OpenGL 4.5 core, vsync off, `GRID^3` cubes, one instanced draw per frame. Defaults are grid 64 and 10 seconds of measurement after a fixed 2 second warmup.

The per-frame matrix fill is Goose (`fill_mats` in `main.goose`), and so are the warmup clock and the BENCH averages. The Win32 window, the OpenGL 4.5 core context, shaders, mesh, upload, draw, timer queries, and pixel read live in `platform.c`. Goose has no function pointers, so a window procedure cannot be a Goose function.

## Build

From this directory:

`goose` must be on `PATH`.

```
goose build -O2 --cc msvc -o cube_bench.exe main.goose
```

That build calls the C runtime sine and links the static C runtime. It is not the study file that loads the shared Visual C runtime. That file was a second compile of the generated C, the Goose runtime, and `platform.c` with `/MD`. `platform.c` also received `/Oi /Ot /arch:AVX2`. The link was `opengl32`, `user32`, and `gdi32`, and the file was 57,344 bytes. `c_flags_msvc` in `main.build` apply to `platform.c` only. `main_ownmath.goose` is the same scene with the sine written in Goose, and `goose build` of that file also links the static C runtime.

## Run

```
.\cube_bench.exe [grid] [measure_seconds]
```

Grid is clamped to 1..128. Measure time is at least 0.5 seconds.

```
.\cube_bench.exe 16 2
```
