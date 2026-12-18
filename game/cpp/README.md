# 3D engine language benchmark (C++)

OpenGL 4.5 stress scene: a grid of spinning lit cubes, one instanced draw per frame, vsync off. `game/rust` and `game/goose` implement the same scene.

```
cmake -S . -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config Release
build\Release\cube_bench.exe [grid] [measure_seconds]
```

Defaults are grid 64 (262144 cubes), 2 seconds of warmup, then 10 seconds measured. The last stdout line starts with `BENCH`.

Release flags: `/O2 /Oi /Ot /GL /arch:AVX2` and `/LTCG`. The matrix loop is a single thread. `std::sin` / `std::cos` on `float` are the C runtime `sinf` / `cosf`. This default Release link is the shared Visual C runtime. `OWN_MATH` selects the in-program sine. The cmake command above does not define it.
