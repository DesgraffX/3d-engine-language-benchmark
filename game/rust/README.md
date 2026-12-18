# 3D engine language benchmark (Rust)

OpenGL 4.5 stress scene: a grid of spinning lit cubes, one instanced draw per frame, vsync off. The scene matches `game/cpp`: same mesh, shaders, camera, matrix layout, upload path, and stdout protocol.

```
$env:RUSTFLAGS="-C target-cpu=native"
cargo build --release
target\release\cube_bench.exe [grid] [measure_seconds]
```

Defaults are grid 64 (262144 cubes), 2 seconds of warmup (not overridable), then 10 seconds measured. Grid is clamped to 1..128. Measure seconds minimum is 0.5.

Release profile: `opt-level = 3`, `lto = "fat"`, `codegen-units = 1`, `panic = "abort"`, `strip = true`, plus `RUSTFLAGS="-C target-cpu=native"`.

The matrix hot loop is one thread. It calls ucrt `sinf` / `cosf` (not `f32::sin` / `f32::cos`) so the CHECK line matches MSVC `std::sin(float)` / `std::cos(float)`. The command above is that shared-runtime build. The in-program sine build is `cargo build --release --features ownmath` with `RUSTFLAGS="-C target-cpu=native -C target-feature=+crt-static"`.

The last stdout line starts with `BENCH`.
