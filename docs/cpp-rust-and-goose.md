# A COMPARISON FOR FOUR KINDS OF PRODUCT WITH:

# C++, Rust, and Goose.

![Rust, C++, and Goose](figures/intro.jpg)

This document is a performance comparison for four products: an application that keeps a database, a desktop 3D game, a WebAssembly on this PC, and the same WebAssembly game on a phone. The desktop scores in this document were measured on one Windows PC. Section 6 is the phone category, and section 7 has the final results.

I am David Deschenes. I work as a technical artist (cw) at Meta, and I am coding my 3D engine on the weekends since a few years. I have spent more than twenty years in real-time 3D: lead programmer of the Decoy3D engine and director of the Institut Desgraff. I was a senior engine programmer at Felix & Paul (FnP), Technicolor, and Ford, and I have taught at Cestar College and the Grasset Institute. The longer record is at [linkedin.com/in/david-deschenes-a31a143](https://linkedin.com/in/david-deschenes-a31a143). I was curious about benchmarking C++, Rust, and Goose because of that engine and because I work in the industry. I wanted to share the work with other developers. This document was translated by AI. I welcome constructive comments and revisions on the repository.

Wouter van Oortmerssen designed Goose: the language, the compiler design, and the coding standards. Claude Fable implemented the compiler and wrote the benchmarks, the samples, and the documentation from that design. That split is the authors line in the Goose repository. Van Oortmerssen also designed Lobster and FlatBuffers, and he is the author of Amiga E, FALSE, and the Cube engine. At Google he worked on WebAssembly tools for the V8 team, including the LLVM backend, WABT, Binaryen, and the wasm-decompile tool. In October 2020 the WebAssembly Community Group made him the champion of Memory64, the 64-bit memory extension, and he implemented it in those tools. He is not the author of WebAssembly itself. The original format was a joint design by engineers at Mozilla, Google, Microsoft, and Apple. The 2017 paper that presents it names Luke Wagner, Andreas Rossberg, Ben Titzer, JF Bastien, Alon Zakai, Andreas Haas, Derek Schuff, Dan Gohman, and Michael Holman.

This study demonstrates which language fits four products that the market actually ships. An application here spends its time building, walking, and releasing variable-size data. A desktop 3D game spends its time writing 262,144 rotation matrices and handing them to the GPU. A desktop WASM game is that same program, compiled by one toolchain and downloaded before the first picture on this PC. A phone WASM game is that same module opened on a phone, where the study grid's frame rate is the measurement. The four workloads expose different things, and the winning language changes with the type of product.

## This computer

Desktop scores on this machine.

| | Processor | Graphics | Memory | System |
|---|---|---|---|---|
| | Intel Core i9-14900KF | NVIDIA GeForce RTX 5080 | 192 GB DDR5-5333 | Windows 11 Pro |
| | 24 cores, 32 threads | 16 GB, driver 617.42 | 4 x 48 GB Kingston | 64-bit |

The bookkeeping application does not draw in 3D. The desktop game and the browser game use the GPU. The application tests ran on December 18, 2026, one after the other. Figures 1, 2, and 3 are captures of the desktop tests while they were running on this PC. Figure 4 is the phone page.

## 1. What each mode measures

The application is one database, written once in each language, each in its ordinary optimized style. The game application is one spinning-cube scene. The program in browser mode is that scene again, under one WebAssembly compiler.

**Table 1.** Three workloads on one computer. The phone category is section 6, so it is not a column of this table. Full results are in section 7.

| | Application | Native game | WASM game |
|---|---|---|---|
| Workload | Two million orders. Variable-size names and item lists, then a dictionary per customer and per sku. | 262,144 spinning cubes, 3,145,728 triangles. OpenGL 4.5, 1280 x 720, vsync off. One write of the 4x4 matrices per frame, then a 16 MB upload. | The same cubes, the same 3,145,728 triangles, and the same matrix write, drawn with WebGL2 in Chrome. Vsync off. The browser downloads the module before the run. |
| Machine | This PC. The GPU is idle. The clock is inside the process and covers build, aggregate, checksum, and free. | This PC and this GPU. One run of each program, in order C++, Rust, Goose, with a pause between them. All three load VCRUNTIME140.dll. | This PC, through Chrome and ANGLE on Direct3D 11. Hardware rendering, confirmed in each log. |
| Compiler | MSVC 19.42.34436, /O2, AVX2, link-time codegen. rustc 1.100.0, fat LTO, native CPU. Goose v2026.6 at -O2. The generated Goose C is /O2 without AVX2 and without link-time codegen. | MSVC 19.42, /O2, AVX2, link-time codegen for C++. rustc 1.100.0, fat LTO, native CPU, panic abort. Goose v2026.6 at -O2, then the same three files again with /MD so the C runtime matches C++ and Rust. | Emscripten 7.0.5. All three at -O3 -msimd128. C++ and Goose also -flto. Rust has no link-time optimization across the Rust/C boundary. The fast-math switch was left off so the matrices stay comparable. |
| Score | Two passes. Each pass discards two warm-ups and keeps the best of the next three. The score in the award table is the pass watched in a console window at 11:40. The 11:36 pass is reported beside it. | Warm up 2 seconds, measure 10 seconds. CPU while writing the matrices, whole frame, GPU timer, FPS, process CPU, GPU use, GPU power, executable size. Table 5 is the pass where all three share the dynamic Visual C runtime. Table 6 is a second 10-second pass: the sine is written in each language, and those files do not import VCRUNTIME140.dll. The product award uses Table 5. | Two separate passes of the same 10 second measure, again C++ then Rust then Goose. The second pass is the one watched on screen. Time to the first frame is measured on the same modules, in Table 10. The phone download there is a 4G calculation, because the localhost transfer was removed. |

## 2. Application mode

The program builds a database from one xorshift32 stream, seed 305419896, then walks the database in order. The argument is the order count. Leaving it off builds 200,000 orders, a short check that the program runs. Both official passes passed 2,000,000, and those are the times below. There are 20,000 customer ids and 5,000 sku ids. Each order has 1 to 8 items. A customer name is 4 to 11 letters, a base-26 encoding of the customer id, so the 20,000 ids stay distinct. A sku is 4 to 8 letters, an s followed by a base-26 encoding of the sku id, so the 5,000 ids stay distinct. Quantity is 1 to 20 and the price is 50 to 20,049 cents.

The second pass mixes every order id, every name, every quantity, and every price into one FNV-1a 64-bit checksum, in the order stored in the database, and totals orders, items, and cents per customer and per sku. The winning customer and the winning sku are the ones with the most cents, and a tie goes to the lexicographically smaller name. The map iteration order is not part of the checksum.

Every process, warm-up and measured, printed the same line: orders 2000000, items 9004025, grand cents 949976039071, customers 20000, skus 5000, top customer zicaa at 70549564 cents, top sku snfeaa at 210598904 cents, FNV 17276597071896359801. The three languages did the same work.

**Figure 1.** The database test on this PC. One live run of C++, Rust, and Goose at 2,000,000 orders. A single run moves a few percent. The scored passes are Tables 2 and 3.

![Figure 1. The database test on this PC.](figures/figure-1-order-book.png)

C++ reserves the data vector and both maps. The names are short enough to live inside the std::string object, and the map keys are views into those strings. Rust reserves the same way. Each Rust name is its own heap allocation, and the map keys are borrows of those strings. Goose stores each order as one variable-size record, letters and items inline, on a grow-only array. Its dictionaries are reserved for 20,000 and 5,000 entries, and the keys are slices into the database. The C++ and Rust programs use their standard libraries. A separate hand-written arena was not part of this run. Goose also compiles one small C file next to the generated program, and that file only reads the memory peak. The generated Goose C is the compiler's ordinary optimized build.

The clock starts before the database is built and stops after the database is freed. The BENCH line is outside that clock. Peak is the most RAM the process used. The number is read after the database is freed, and freeing the database does not erase it. Goose asks Windows for a large block of memory for its data. That request is not RAM in use. The peak below is the RAM actually used, from the same Windows counter in all three programs.

**Table 2.** Watched pass, console window, 11:40. Two warm-ups discarded. The best value in each row is marked.

| | C++ | Rust | Goose |
|---|---:|---:|---:|
| Measured run 3, ms | 1050.774 | 967.750 | **514.833** |
| Measured run 4, ms | 1033.687 | 977.077 | **509.881** |
| Measured run 5, ms | 1051.935 | 971.175 | **525.343** |
| Best of the three, ms | 1033.687 | 967.750 | **509.881** |
| Peak bytes on that best run | 600,076,288 | 694,050,816 | **247,513,088** |
| Peak, million bytes | 600.1 | 694.1 | **247.5** |
| Executable, bytes | 264,192 | **160,768** | 179,712 |

**Table 3.** Earlier pass, 11:36, same protocol, before the console window. Same checksum.

| | C++ | Rust | Goose |
|---|---:|---:|---:|
| Best of three, ms | 1091.496 | 912.925 | **508.809** |
| Peak bytes on that best run | 600,080,384 | 693,780,480 | **247,517,184** |
| Peak, million bytes | 600.1 | 693.8 | **247.5** |

Goose is first on time and first on memory in both passes. On the watched pass the best times are 509.881 ms, 967.750 ms, and 1,033.687 ms, so Goose is 2.03 times the C++ speed and 1.90 times the Rust speed. The RAM peak is 247.5 MB for Goose, 600.1 MB for C++, and 694.1 MB for Rust. C++ uses 2.42 times as much memory as Goose, and Rust uses 2.80 times as much. On the earlier pass the time ratios were 2.15 and 1.79, and the memory ratios were the same 2.42 and 2.80. Inside the watched measured runs, C++ moved 1.8 percent from its best to its slowest, Rust moved 1.0 percent, and Goose moved 3.0 percent. Across the two passes, C++'s best moved from 1,091 ms to 1,034 ms and Rust's best moved from 913 ms to 968 ms. Goose stayed at 509 ms. The slowest watched Goose run, 525 ms, is still well ahead of the fastest Rust run in that pass.

The memory order and the time order are not the same ranking. Goose, then C++, then Rust is the memory order. Goose, then Rust, then C++ is the time order. C++ keeps these short names inside the string object, so it allocates less than Rust. Rust still finishes the database sooner than that C++. Goose keeps the name in the record itself, which is the layout this program is built to expose. The executable sizes are all small. Rust is the smallest of the three application binaries, then Goose, then C++.

Table 4 is the launch, measured apart from the database. The clock runs from process creation until the program prints that it has entered main, and it stops before the database starts. The application does not draw, so this is time until the program is running, not time to a picture. Each language was started three times with an order count of one. The first start of each newly built file was the slow one. The two starts after it reached main in about 8 to 13 ms. A download is not added. These programs are already on the machine. The 4G transfer later in this study is for the WebAssembly game only.

**Table 4.** Time until the application is running. The lowest value in each row is marked. The clock stops at the first line of main, before the database. Tables 2 and 3 stay the scored database.

| | C++ | Rust | Goose |
|---|---:|---:|---:|
| Enter main, launch 1, ms | 34.8 | **24.8** | 59.1 |
| Enter main, launch 2, ms | 10.3 | 13.0 | **8.4** |
| Enter main, launch 3, ms | 11.8 | 11.3 | **10.4** |
| Median enter-main, ms | 11.8 | 13.0 | **10.4** |

## 3. Desktop 3D game

Each language runs the same picture. A grid of 64 x 64 x 64 cubes spins in place. Each cube is 6 faces, and each face is 2 triangles, so one cube is 12 triangles. Grid 64 draws 3,145,728 triangles per frame. Grid 16, used as the phone check, is 4,096 cubes and 49,152 triangles. The spacing is 1.25 and the cube scale is 0.45. The camera, the 50-degree perspective, the depth test, back-face culling, the clear color, the mesh, and the lighting are the same specification in all three programs. Every frame writes one 4x4 matrix per cube, 1,048,576 calls to sine and cosine, then uploads 16,777,216 bytes to the GPU and draws. The window and the OpenGL context for Goose live in a C file, because Goose has no function pointers and cannot be a Win32 window procedure. The matrix loop itself is Goose.

**Figure 2.** The native game on this PC. The C++ window, with the 64-cubed grid on screen. Rust and Goose open this same scene.

![Figure 2. The native game on this PC.](figures/figure-2-native-game.png)

The pass where all three programs load the same shared Visual C runtime ran on the afternoon of 18 December 2026: C++, then Rust, then Goose, with a pause between them. Each warmed up for 2 seconds and was measured for 10 seconds. All three executables import VCRUNTIME140.dll and the Universal CRT, so sine and cosine come from the same shared math library. C++ and Rust were already linked that way. Goose's ordinary MSVC build asks for the static C runtime, and that file does not import VCRUNTIME140.dll. For this pass the generated C, the Goose runtime, and platform.c were compiled again with /MD and linked to the shared runtime. The CHECK matrices matched across the three languages, including the grid-64 translation of -39.375. The center pixel was 160, 70, 27 for C++ and Rust and 161, 71, 27 for Goose. The occlusion counts were 8,116,936, 8,116,921, and 8,116,979, and the GL error was 0. The morning Goose executable, the static link, was 240,128 bytes and its 10-second frame was 205.90 fps. That run is not in Table 5, because the C runtime was not the same dependency.

**Table 5.** Native game frame, one 10-second run each, dynamic Visual C runtime in all three. Shaded cells are the best measured FPS and the smallest executable. GPU time is a timer query read two frames later. Process CPU is a share of one core. GPU use and power are nvidia-smi samples taken while the GPU was at or above 15 percent.

| Language | FPS | CPU update ms | CPU frame ms | GPU ms | Process CPU | GPU use | GPU power | Executable |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| C++ | **219.31** | 4.538 | 4.559 | 2.294 | 126.5% | 64% | 76.8 W | **27,136** |
| Rust | 209.13 | 4.759 | 4.781 | 2.294 | 125.7% | 60% | 76.1 W | 139,776 |
| Goose | 211.62 | 4.703 | 4.725 | 2.295 | 127.0% | 62% | 75.9 W | 57,344 |

The graphics card finishes in 2.29 ms in all three, while the program is still writing the matrices. The order of the frame rate is the order of the time spent writing the matrices: C++ 4.538 ms, Goose 4.703 ms, Rust 4.759 ms, a spread of about five percent. C++ wins because MSVC with AVX2 and link-time optimization keeps the loop in registers. The generated Goose C is an SSE2 loop that reloads its stack pointers from globals. Rust uses AVX instructions, and it slows down where those instructions meet the sine and cosine calls. Those calls now enter the same shared math library in all three, so the remaining gap is the loop, not a private copy of the C runtime. Taking the GPU out of this loop would leave the same winner. A shipping game also builds and frees variable-size data. That work is the database in section 2, on this same PC, and Goose wins it. The frame timed here is the time spent writing the matrices, and C++ wins that work.

Look at the Executable column in Table 5. Those three files load VCRUNTIME140.dll. C++ is 27 KB. Goose, built the same way, is 57 KB and still carries the Goose language runtime. Rust is 140 KB. The morning Goose file contained the C runtime and the math library, which is why that file was 240 KB. Next to textures and audio, all three are small. These sizes are the game binaries. The database binaries in Table 2 are a different build.

Table 5 measures the three languages calling the same sine function in the C library. A second pass, the same afternoon, asks what happens when each language writes its own sine. The scene does not change: the same grid, the same two angles per cube, and the same four evaluations. The function changes. Each language computes sine and cosine with one Cody-Waite reduction and the Cephes single-precision polynomial, the same constants and the same parentheses. The reduction multiplies by 4/pi, truncates toward zero, clears the low bit after adding one, and subtracts a three-constant split of pi/4 whose leading term, 0.78515625, is exact in f32. The polynomial is the Cephes minimax on the reduced argument. There is no lookup table. The fast-math switch was not passed, and the C++ file was compiled /fp:precise. A fused sine-and-cosine, which would reduce each angle once, was not used, so the loop still makes four calls.

That polynomial was compared with the Microsoft sine and cosine on every 0.0001 radian from -40 to 40, which covers this scene. The largest absolute error was 5.960e-8. Sine stayed within 1 ulp of the library function and cosine within 2. At time = 1 second the printed CHECK matrices of the three own-math programs match one another to eight decimals, on every element of cube 0 and cube 1, including the translation -39.375. An error of about 6e-8 can move a last printed digit relative to Table 5. The translation is the grid position, so it is -39.375 in both passes. The center pixel was 160, 70, 27 for C++ and Rust and 161, 71, 28 for Goose. The occlusion counts were 8,116,901, 8,116,216, and 8,116,942. The GL error was 0.

The three scored files do not import VCRUNTIME140.dll. C++ was compiled /MT, with /O2 /Oi /Ot /GL /arch:AVX2 /fp:precise and link-time optimization, to a separate file, so the Table 5 executable stayed 27,136 bytes. Rust was the release profile with target-cpu=native and crt-static, in a separate target directory, so its Table 5 executable stayed 139,776 bytes. Goose was an ordinary goose build of main_ownmath.goose, which links the static C runtime, and cube_bench.exe stayed the morning file of 240,128 bytes. dumpbin /DEPENDENTS lists OPENGL32, USER32, GDI32, and KERNEL32 for all three. The Rust file also lists ntdll and api-ms-win-core-synch. None lists VCRUNTIME140.dll. Writing the matrices does not call the library sine. Startup, the window, printf, and the one square root in the camera still use the static C library. This matrix writing no longer asks that library for a sine. The files are 171,008 bytes, 290,304 bytes, and 236,032 bytes.

The pass used the Table 5 protocol: C++, then Rust, then Goose, four seconds between them, grid 64, two seconds of warmup, ten seconds measured. GPU samples are nvidia-smi while the GPU was at or above 15 percent: 39, 40, and 39 samples. The averages of those samples are 72.0 percent and 80.7 W, 95.4 percent and 88.0 W, and 26.5 percent and 53.2 W. The table shows 72, 95, and 26.

**Table 6.** The same native frame, with sine and cosine written in each language and with no import of VCRUNTIME140.dll. One 10-second run each, same order and same warmup as Table 5. The best measured FPS and the smallest executable are marked. This table does not replace Table 5.

| Language | FPS | CPU update ms | CPU frame ms | GPU ms | Process CPU | GPU use | GPU power | Executable |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| C++ | 250.23 | 3.971 | 3.996 | 2.294 | 127.3% | 72% | 80.7 W | **171,008** |
| Rust | **336.54** | 2.155 | 2.971 | 2.312 | 115.6% | 95% | 88.0 W | 290,304 |
| Goose | 86.65 | 11.506 | 11.541 | 2.299 | 110.7% | 26% | 53.2 W | 236,032 |

Rust's matrix update fell from 4.759 ms in Table 5 to 2.155 ms. The frame, 2.971 ms, now sits near the GPU query of 2.312 ms, and the GPU was busy at 95 percent and 88.0 W. C++ moved from 4.538 ms to 3.971 ms, and the frame time is still the time spent writing the matrices. Goose moved the other way, from 4.703 ms and 211.62 fps with the shared sine to 11.506 ms and 86.65 fps with the polynomial written in Goose. The GPU waited, at 26 percent and 53.2 W. The disassembly of the polynomial is scalar vmulss in the C++ file and packed vmulps, including 256-bit multiplies, in the Rust file. Both files also contain scalar double fused multiply-adds. Those instructions sit in the statically linked C library. The polynomial multiplies themselves are the vmulss and vmulps operations, and the fast-math switch was not passed.

The three programs follow the same steps in the source code, and the printed matrices used to check them are the same. Goose therefore computed the same matrices, at the decimals that are printed. The code generator stayed slower. Goose lowers the truncating cast through gs_f2iwrap, a range test and then a conversion, and the generated matrix code still reloads its data-stack globals. C++ and Rust lower that cast to one truncating conversion and then inline the arithmetic. A Goose game that can call the C library should keep calling it: Table 5 is that program, and it is the faster Goose by about 2.4 times on this matrix writing. Table 6 is not a reason to delete the platform math library from a shipping game. It is the cost of this polynomial when each compiler is left on its ordinary release settings.

Table 7 measures how long you wait before the native game shows its first picture. It was a separate short run, done in the morning. A print ran immediately after the first SwapBuffers, and an outside clock ran from process creation until that line. The grid was the same 64 cubed scene. The run then measured for 1 second and exited, so it does not replace Table 5 or Table 6. The first launch of each file took longer than the two after it. The warm launches sit between 144 and 156 ms, and the medians are about 10 ms apart. C++ and Rust already loaded VCRUNTIME140.dll. The Goose launches in this table are the static-runtime file, so they are not the Table 5 executable, the one that loads the shared Visual C runtime and they are not the Table 6 polynomial. The time to the first picture was not measured again. No download is added.

**Table 7.** Time until the native game shows its first picture, morning binaries. The lowest value in each row is marked. The Goose column is the static C runtime, 240,128 bytes. Table 5 is the 10-second score with the shared Visual C runtime. Table 6 was not given a new clock for the first picture.

| | C++ | Rust | Goose |
|---|---:|---:|---:|
| First picture, launch 1, ms | 185.3 | **172.6** | 199.3 |
| First picture, launch 2, ms | **144.3** | 155.4 | 144.5 |
| First picture, launch 3, ms | **144.6** | 150.2 | 148.9 |
| Median first picture, ms | **144.6** | 155.4 | 148.9 |

## 4. Desktop WASM game mode

The three programs were compiled again, this time to WebAssembly, and ran in Chrome one after another. Each program spends its time writing the cube rotation matrices. One shared C platform creates the WebGL2 context, the mesh, the camera, and the shaders. The languages differ only in that matrix work and in the runtime each compiler brings. The loop is a blocking main, not a refresh-paced callback, so the monitor refresh does not cap the three programs at the same rate. AVX does not exist in this target. Every language gets 128-bit SIMD. That removes the advantage MSVC's AVX2 path had in the native run, which is the fair phone-browser comparison: a phone would compile this WASM, not the native Windows binary.

Chrome reported the renderer as ANGLE on the NVIDIA GeForce RTX 5080, Direct3D 11, in every log. The CHECK matrices match across the three languages to eight decimal places, including the grid-64 translation of -39.375, and the GL error is 0. Two things the native table has, this browser does not. Chrome on this machine does not expose the disjoint GPU timer, so per-frame GPU time is absent and the logs print 0. WebGL2 does not provide the occlusion-sample counter. The process-CPU figure printed by the page is 100 percent in every language, because the Emscripten clock follows the tab and the loop never sleeps. It is not comparable to the native 126 to 127 percent of one core in Table 5. GPU use and power below come from nvidia-smi samples taken while the GPU was at or above 15 percent, which drops the Chrome-launch samples and the sample after the window closed.

**Figure 3.** The WASM game in Chrome, after the cubes were on screen. C++ module, WebGL2, hardware RTX 5080 through ANGLE. The lines under the grid are the page's own log from that moment.

![Figure 3. The WASM game in Chrome.](figures/figure-3-wasm.png)

**Table 8.** First WASM pass, 10:54. Goose leads by about 1.2 percent over Rust and about 3 percent over C++.

| Language | FPS | Frames | CPU update ms | CPU frame ms | GPU use | GPU power | Center pixel |
|---|---:|---:|---:|---:|---:|---:|---|
| C++ | 93.40 | 934 | 10.690 | 10.706 | 23.2% | 49.8 W | 162, 71, 28 |
| Rust | 95.32 | 954 | 10.477 | 10.491 | 23.4% | 50.4 W | 161, 71, 28 |
| Goose | **96.46** | 965 | 10.353 | 10.367 | 23.3% | 49.3 W | 161, 71, 28 |

**Table 9.** Second WASM pass, 11:03, watched on screen. Rust leads. Goose and Rust have swapped places inside a band of about two percent. C++ stays at 93.3 fps.

| Language | FPS | Frames | CPU update ms | CPU frame ms | GPU use | GPU power | Center pixel |
|---|---:|---:|---:|---:|---:|---:|---|
| C++ | 93.29 | 933 | 10.703 | 10.719 | 22.7% | 49.8 W | 160, 70, 27 |
| Rust | **95.26** | 953 | 10.482 | 10.497 | 24.0% | 49.3 W | 161, 71, 27 |
| Goose | 94.36 | 944 | 10.581 | 10.598 | 23.7% | 49.2 W | 160, 70, 27 |

One frame takes 10.4 to 10.7 ms, and that is the same as the time spent on the CPU. On this PC the graphics card finishes drawing while the program is still writing the cube matrices, so the card is not the slow part. The graphics card was about 23 percent busy, and it drew about 50 W for all three, against about 2.29 ms, 60 to 64 percent, and about 76 W in the Table 5 native run. Writing the matrices here is about 2.2 to 2.4 times slower than that same work in the native game. The rank change from the native run is the compiler change: one clang, the same SIMD width, and the MSVC AVX2 path is gone. A one-percent lead that swaps when the test is repeated is a tie for this desktop frame rate. The phone rows in Table 14 are a separate result.

Table 10 is the other half of that browser benchmark: the compressed download, and the time from the page starting to load until the first picture. The modules are the scored files. They were not rebuilt for this clock, and the 10:54 and 11:03 logs were not rewritten. Each of the three launches used a fresh Chrome profile, so the compile was cold, on the 64 cubed grid. The clock is the page time origin, read at the first draw of the cubes and the flush that presents them. The localhost transfer, between 4 and 18 ms, is subtracted, so the measured first-frame column has a download time of zero. That column is compile, WebGL setup, and the first writing of the matrices on this PC. The medians are 428.5 ms, 407.3 ms, and 464.3 ms. Rust is a little sooner to the local picture. The three launches of one language move by more than the gap between C++ and Rust.

The phone download is calculated, because that localhost transfer was taken out. The rate is the WebPageTest 4G profile, 9 Mbit/s down, the same nominal downlink Chrome DevTools calls Fast 4G. Transfer time uses Brotli, the compression a browser requests before gzip. Brotli changes the download size and does not change the frame rate after the module is compiled. The Brotli download is the WebAssembly module plus the JavaScript file, times eight, divided by 9,000,000, then rounded to the nearest millisecond. The same profile also names a 170 ms round trip. That wait is the same length for all three, so it is not in the sum. The sums are 454.5 ms for C++, 475.3 ms for Rust, and 511.3 ms for Goose. C++ leads that sum by 20.8 ms. Each language's three cold launches already span more than that, so one start can land the other way. The file-size order does not move.

**Table 10.** WASM compressed size, calculated 4G download, and time to the first frame. The download is the WebAssembly module plus the JavaScript file that loads it. The measured download was removed, so the 4G row replaces a zero. The lowest value in each row is marked. Frame rate stays in Tables 8 and 9.

| | C++ | Rust | Goose |
|---|---:|---:|---:|
| Gzip files, bytes | **32,942** | 87,289 | 57,881 |
| Brotli files, bytes | **29,480** | 76,580 | 52,317 |
| 4G download, 9 Mbit/s, ms | **26** | 68 | 47 |
| First frame, launch 1, ms | 430.6 | **423.4** | 464.3 |
| First frame, launch 2, ms | **368.0** | 407.3 | 456.7 |
| First frame, launch 3, ms | 428.5 | **380.1** | 527.5 |
| Median first frame, ms | 428.5 | **407.3** | 464.3 |
| Median plus 4G, ms | **454.5** | 475.3 | 511.3 |

## 5. Data sizes

There are two data sizes to explain. One is how much RAM the database uses while it runs. The other is the size of the files you ship: the browser download, and the native game program on disk. Peak memory, in section 2, is how much RAM the database holds while it works. On the watched pass that RAM peak is 247.5 MB for Goose, 600.1 MB for C++, and 694.1 MB for Rust. The sizes in this section are what a browser downloads before the WASM game runs, and what the native game executable weighs once all three share the Visual C runtime. Tables 4 and 7 are launch clocks on this PC, with no download added. For a browser game the player feels that compressed download directly, as part of the wait before the first frame in Table 10. Browsers request Brotli first and fall back to gzip. Table 11 is the built game files compressed the way a static host ships them: gzip at level 9, and Brotli at quality 11. The player waits on the WebAssembly module and the JavaScript file that loads it, together. Compression does not change the frame rate after the module has been compiled. The Table 6 files are a different link, 171,008, 290,304, and 236,032 bytes, because the C runtime sits inside the executable. They are not this table.

**Table 11.** Bytes on disk for the game. The executable column is the desktop cube program that loads the shared Visual C runtime, not the database, not the static Goose link, and not the Table 6 files. The smallest game executable and the smallest Brotli download are marked. All figures are measured file sizes.

| Language | Game executable | WASM module | JS loader | WASM + JS raw | gzip | Brotli |
|---|---:|---:|---:|---:|---:|---:|
| C++ | **27,136** | 46,990 | 30,021 | 77,011 | 32,942 | **29,480** |
| Rust | 139,776 | 130,783 | 74,339 | 205,122 | 87,289 | 76,580 |
| Goose | 57,344 | 67,977 | 75,796 | 143,773 | 57,881 | 52,317 |

Usually WebAssembly compresses to about 44 to 48 percent of its raw size. The JavaScript file that loads that module is repetitive text, so it compresses further, to about 26 to 28 percent of its raw size. C++ is the smallest game file a player or an installer sees: 27,136 bytes native, and 29,480 bytes for the Brotli download. The Goose game that loads that shared runtime is 57,344 bytes. Goose's WebAssembly module is smaller than Rust's, 67,977 bytes against 130,783, because the Rust module carries more of its standard library. Together, Goose's Brotli download is 52,317 bytes and Rust's is 76,580. The C++ download is 56 percent of the Goose download and 38 percent of the Rust download.

**Table 12.** The 4G transfer, shown as arithmetic. Bytes times eight, divided by 9,000,000 bit/s. WebPageTest labels that downlink 4G. Rounded to the nearest millisecond. This was not a timed download. The rounded row is the 4G row of Table 10.

| | C++ | Rust | Goose |
|---|---:|---:|---:|
| Brotli files, bytes | 29,480 | 76,580 | 52,317 |
| Times eight, bits | 235,840 | 612,640 | 418,536 |
| At 9,000,000 bit/s, ms | 26.2 | 68.1 | 46.5 |
| Rounded to 1 ms | **26** | 68 | 47 |

At 9 Mbit/s the gap between the smallest and the largest of these three code downloads is 42 ms. That is real, and it is also small next to a texture pack, a soundtrack, or a shader cache. For this cube test the language does not shorten a wait a player can feel once the art is large. For a small web toy with no asset pack, the code column is the wait, and Table 10 adds the desktop compile and the first writing of the matrices on top of it. A long-running tool cares about the RAM peak in section 2. A player waiting to start a match cares about Tables 10 and 11.

## 6. Phone WASM game mode

The phone and this PC answer different questions. On this PC, WebAssembly is judged by how long you wait before the game starts. On a phone, it is judged by the frame rate on the study grid, which is grid 64.

Tables 8 and 9 are WebAssembly on this PC, on the RTX 5080. Those runs reached 93 to 96 frames per second, and the graphics card used about 50 W. A phone does not have that card, so those numbers are not phone results. Table 10 is that desktop Chrome time plus a calculated 4G download. The same three files have the same size on a phone: at 9 Mbit/s, the 4G time does not change. Eight phones then ran the same scene, one pass each, on 18 December 2026. The picture is still 1280 by 720. Table 14 has two sections. Grid 16 runs for 4 seconds and draws 49,152 triangles. Grid 64 runs for 10 seconds, draws 3,145,728 triangles, and is the grid this study uses. Table 15 is the download size and the time to the first frame. Those three files are the same on every phone, so they are not extra columns in Table 14.

**Figure 4.** The phone page, shown on the LG Wing: the menu, the phone report, and one run while the cubes are drawing.

![Figure 4. The phone page on the LG Wing.](figures/figure-4-phone.png)

**Table 14.** Benchmarking eight phones. The grid-16 section is 4 seconds and 49,152 triangles. The grid-64 section is 10 seconds, 3,145,728 triangles, and is the study grid. The highest frame rate in each row is marked, except the A55 Rust grid-16 cell, which is printed but not marked. The picture is 1280 by 720. gpu_ms is 0 on every line. The iPhone 16e and the iPhone XR used Safari. The iPhone 15 used Chrome. The iPhone 17 Pro used Edge. Every Android phone used Chrome. Chrome reports those phones as Android 10, so the GPU string is the identity. The LG Wing log is the older page: it records gl_error 1280. The other seven rejected the GPU timer and then recorded gl_error 0.

| Phone | Browser | GPU | Grid | Triangles | C++ | Rust | Goose |
|---|---|---|---:|---:|---:|---:|---:|
| iPhone 17 Pro | Edge | Apple GPU | 16 | 49,152 | 6339.00 | **6973.25** | 6473.75 |
| iPhone 16e | Safari | Apple GPU | 16 | 49,152 | 6371.50 | **6817.30** | 6496.25 |
| iPhone 15 | Chrome | Apple GPU | 16 | 49,152 | 5609.75 | **5775.25** | 4984.00 |
| Samsung S26 Ultra | Chrome | Adreno 840 | 16 | 49,152 | **7292.32** | 6648.08 | 6079.50 |
| iPhone XR | Safari | Apple GPU | 16 | 49,152 | 2403.25 | **2491.25** | 2477.88 |
| Galaxy S23 FE | Chrome | Adreno 730 | 16 | 49,152 | **1800.82** | 1771.82 | 1702.57 |
| Galaxy A55 | Chrome | Xclipse 530 | 16 | 49,152 | 2046.40 | 1246.76 | 2199.20 |
| LG Wing | Chrome | Adreno 620 | 16 | 49,152 | **465.70** | 461.79 | 443.72 |
| iPhone 17 Pro | Edge | Apple GPU | 64 | 3,145,728 | 97.23 | **106.77** | 75.53 |
| iPhone 16e | Safari | Apple GPU | 64 | 3,145,728 | 91.00 | **96.07** | 74.70 |
| iPhone 15 | Chrome | Apple GPU | 64 | 3,145,728 | 74.19 | **76.24** | 65.51 |
| Samsung S26 Ultra | Chrome | Adreno 840 | 64 | 3,145,728 | 61.21 | **63.90** | 60.04 |
| iPhone XR | Safari | Apple GPU | 64 | 3,145,728 | 35.99 | **37.04** | 31.05 |
| Galaxy S23 FE | Chrome | Adreno 730 | 64 | 3,145,728 | **31.42** | 30.82 | 29.90 |
| Galaxy A55 | Chrome | Xclipse 530 | 64 | 3,145,728 | 25.25 | **26.62** | 25.03 |
| LG Wing | Chrome | Adreno 620 | 64 | 3,145,728 | 13.69 | **13.98** | 13.68 |

**Table 15.** This table compares the download size and time to the first frame for each language. The Brotli download is the WebAssembly module plus the JavaScript file that loads it. That is the file a browser requests before gzip. The 4G column is that download at 9 Mbit/s, the same calculation as Table 10, not a download timed on a phone. The first frame is the median on this PC from Table 10. The phones did not time a first frame. The lowest value in each column is marked.

| Language | Brotli files, bytes | 4G download, ms | First frame on this PC, ms | First frame plus 4G, ms |
|---|---:|---:|---:|---:|
| C++ | **29,480** | **26** | 428.5 | **454.5** |
| Rust | 76,580 | 68 | **407.3** | 475.3 |
| Goose | 52,317 | 47 | 464.3 | 511.3 |

C++ has the smallest download: the WebAssembly module and the JavaScript file that loads it, compressed together. That download is also the shortest calculated 4G transfer. Rust shows the first picture sooner when the download is left out. Add the 4G transfer and C++ is ahead by 20.8 ms. A cold launch already varies by more than 20.8 ms, so another start can land the other way.

On the grid-64 rows, the iPhone 17 Pro and the iPhone 16e keep C++ and Rust near the desktop WebAssembly rate, and Goose falls to about 75 fps. Writing the matrices stays near 13 to 15 ms while the other two fall to about 9 to 11 ms. On the S26 Ultra, the S23 FE, the A55, and the Wing, the whole frame is longer and the three languages sit close together. Writing the matrices on the Wing at grid 64 takes about 73 ms, against about 10.5 ms for that same work on this PC. Goose is the slowest of the three on every grid-64 row. An earlier grid-64 pass on the Wing had C++ slightly ahead of Rust, 13.65 fps against 13.60, so that phone's two-percent lead is not stable. On grid 16 the center pixel is 208, 92, 36, except the Wing C++ line, which is 209, 92, 36, and the A55, which is 208, 91, 36. On the A55, the Rust grid-16 cell prints 1,246.76 frames per second, but 8,860 frames in 4.0004 seconds is not that rate, so that cell is not marked. Its grid-64 line is consistent.

A native phone application, compiled to ARM and linked against the phone's own graphics API, was not built and was not run. Table 14 is the phone frame rate. Table 15 is the download and the desktop first frame. The frame-rate rows do not replace that download. Tables 4 and 7 are Windows launches. Table 6 is the Windows pass where each language writes its own sine.

## 7. Winner by product

There is a programming language winner for each use. For a database, the question is whether it fits in memory. For a desktop 3D game, the question is whether the frame rate stays steady. For a web page on this PC, the question is whether it starts before the player leaves. For the same page on a phone, the question is whether the frame rate stays steady.

**Table 13.** One winner per product. The desktop rows were measured on this computer. The phone row is section 6. It is not a claim that the other two cannot ship. The native row is Table 5.

| Product people use | What that market needs | What was measured | Winner |
|---|---|---|---|
| Single-threaded application. Tools, compilers, content pipelines, and services whose time is variable-size data on one core. | Throughput and RAM. Someone runs the program for minutes or hours. Less memory and a shorter run both save time. | Watched database: Goose 509.881 ms and 247.5 MB, Rust 967.750 ms and 694.1 MB, C++ 1,033.687 ms and 600.1 MB. Same checksum. The 11:36 pass ranked the same way. Time until main, Table 4, is about 10 to 13 ms and does not close that gap. | <img src="figures/win-goose.png" alt="Goose" width="88"> |
| Native 3D game. A desktop or console title with its own window, a render thread, and an asset pipeline. Threads and an OS callback are part of the product. | A held frame time, a driver and an engine the industry already staffs, and a binary that is lost in the noise next to the assets. | All three load the shared Visual C runtime. C++ runs the frame at 219.3 fps against 211.6 for Goose and 209.1 for Rust. The GPU is tied at 2.29 ms. Executables are 27 KB, 57 KB, and 140 KB. The static Goose file, 240 KB, is not this score. Table 6, where the sine is written in the program, is a different question and is not this award. | <img src="figures/win-cpp.png" alt="C++" width="88"> |
| Desktop WASM game. The same program in Chrome on this PC. The code arrives as WebAssembly, and the wait before play is part of the product. | Time to the first frame on this PC. Art dominates the download of a real game. One language still wins on code size. | On this desktop the frame rate is a tie: about 93 fps for C++ and 94 to 96 fps for Rust and Goose. Brotli download 29.5 KB for C++, 76.6 KB for Rust, and 52.3 KB for Goose. Median time to the first frame on this PC, localhost transfer removed: 428.5 ms, 407.3 ms, 464.3 ms. Plus a calculated 4G transfer at 9 Mbit/s: 454.5 ms, 475.3 ms, 511.3 ms. The 20.8 ms lead is inside the spread of the cold launches. Table 15 is this row. | <img src="figures/win-cpp.png" alt="C++" width="88"> |
| Phone WASM game. The same scene in a phone browser. | A held frame rate on the study grid. The modules are the desktop files. This row does not time a phone download or a phone first frame. | Table 14, grid 64, one pass, 3,145,728 triangles. Rust leads seven phones. On the iPhone 17 Pro and the iPhone 16e, Rust is 106.77 and 96.07 fps and Goose falls to about 75. On the Galaxy S23 FE, C++ is 31.42 and Rust is 30.82. On the slower phones the three stay close. Goose is last on every grid-64 row. Grid 16 is a shorter check and is not this award. No phone returned a GPU time. | <img src="figures/win-rust.png" alt="Rust" width="88"> |

Goose is the winner for a new single-threaded application whose time goes into variable-size records and dictionaries, which is what this database is. On the watched pass it finished in 510 ms and 247.5 MB. Rust took 968 ms and 694 MB. C++ took 1,034 ms and 600 MB. The earlier pass ranked the same way. The margin is large enough that the movement between the two passes does not change the award. The C++ program already reserves its storage and keeps short names inside the string object, so this gap is against that library, on this one program. A plugin host, a thread pool, or a window procedure sits outside the award. Goose has no function pointers and no shared memory. Rust and C++ cover that market. Rust is the closer of the two when this database is the workload and memory safety is a requirement. C++ is the closer when the program must absorb an existing C++ codebase. Table 4 is time until main, about 10 to 13 ms on a warm start. That does not change the award. Rust is still the smallest application binary, in Table 2.

C++ is the winner for a native game that calls the platform math library. On the pass where all three load VCRUNTIME140.dll, it won the frame this study uses for the award, and it produced the smallest game executable. The margin from C++ to Rust is about five percent, which will not decide a fun game by itself. Goose sits between them, at 211.6 fps and 57 KB. Rust is the alternative when the team wants memory safety and will accept slightly slower matrix writing and a 140 KB binary. A shipped 3D title still includes the window, the threads, and the graphics driver. In this study the window and the threads are written in C, and the timed frame favors C++. The database result does not move this award, because a frame is not a database. The morning time to the first picture is close across the three languages, with warm medians of 144.6 ms, 155.4 ms, and 148.9 ms. The Goose file in that launch was the static runtime.

Table 6 answers a different question, and it does not move the award above. With the sine written in the program, and with no import of VCRUNTIME140.dll, Rust runs the frame at 336.54 fps, C++ at 250.23, and Goose at 86.65. Rust finished writing the matrices faster than the graphics card finished drawing. C++ remains the smallest of those three files, at 171,008 bytes against 236,032 and 290,304. A team that ships with the platform math library should start from Table 5. A team that wanted the comparison to be the language's own arithmetic, rather than a call into the shared C library, should read Table 6. On that reading Rust leads the frame, and Goose should keep the library call, because Table 5 is the faster Goose.

C++ is the winner for a desktop WASM game, on the criterion measured on this PC: the wait before play. On this desktop the frame rates do not separate the languages once they share a compiler and a SIMD width. Rust reaches the first local picture a little sooner. The measured download was removed, so the phone wait adds a 4G transfer at 9 Mbit/s. That sum is 454.5 ms for C++, 475.3 ms for Rust, and 511.3 ms for Goose. C++ leads by 20.8 ms, which sits inside the spread of the three cold launches. Table 15 is that size, that 4G time, and this PC's first frame. The phone frame rate does not replace that sum. The database in section 2 has not been measured under WebAssembly, and this award does not cover a web game whose CPU time is that kind of work. The assets of a real game should be Brotli-compressed either way. They, not these modules, will set the wait when the art is large. For a small web game on this PC, one language still wins on code size, and that language is C++.

Rust is the winner for the phone WASM game on the study grid. Table 14's grid-64 section is that measurement. Rust leads seven of the eight phones. The gap is large on the iPhone 17 Pro and the iPhone 16e, where Goose falls to about 75 fps. On the Galaxy S23 FE, C++ leads by a small margin, 31.42 fps against 30.82, and on the slower phones the three stay close. Goose is last on every grid-64 row. Grid 16 is a different workload and is not this award. No phone returned a GPU time, and no phone timed a first frame. Table 15's download is the desktop files, so it does not pick the phone winner. Decoy3D is my Windows application, and it can export a WASM game. This phone row fits trying Rust for that exported game. Table 6 is a Windows own-math pass and does not transfer to WebAssembly. Table 5 still favors C++ on the equal-runtime native frame, by about five percent, and Decoy3D is an existing C++ codebase, so these results do not give a sufficient reason to modify the 3D engine to another language.

Goose is a new language. These scores are Goose v2026.6, measured on 18 December 2026. I could run another series of these tests in the future and compare how the performance evolves.

## 8. Sources and how to repeat the runs (Appendix)

The authors line cited above is the one published with the Goose repository. Goose here is v2026.6, runtime 7dae532b125a. The C++ compiler for the database is 19.42.34436. rustc is 1.100.0. The sources are one repository. The paths below are directories inside it.

Database: `app/cpp`, `app/rust`, and `app/goose`. The executable takes the order count. No argument means 200,000 orders, a short check, and that run will not match the tables. Both passes in section 2 were started with 2,000,000, two warm-ups, then three measured runs, C++ then Rust then Goose, with four seconds between languages. The watched console window is the 11:40 pass. The 11:36 pass used the same protocol. Figure 1 is a later single run of the same three programs, kept as a picture of the test.

Native game: `game/cpp`, `game/rust`, and `game/goose`. The executable takes an optional grid and a measure length in seconds. No arguments means 64 cubes on a side, 262,144 cubes, for 10 seconds. Figure 2 is the C++ window while that grid is on screen. Table 5 is the afternoon pass, grid 64 and 10 seconds, C++ then Rust then Goose. C++ and Rust are the release executables, 27,136 and 139,776 bytes, both importing VCRUNTIME140.dll. Goose for that pass was the generated main.c, goose_runtime.c, and platform.c compiled with `cl /O2 /MD`. platform.c also received `/Oi /Ot /arch:AVX2`. The link was opengl32, user32, and gdi32, and the file is 57,344 bytes and imports VCRUNTIME140.dll. The morning static Goose file stayed on the measurement machine and is not in this repository. That file was 240,128 bytes. Table 7 used a later morning build that printed once after the first SwapBuffers, launched as grid 64 and 1 second of measuring. That print was removed afterward, and the scored static executable was restored.

Table 6 is a later pass the same afternoon. The sine and cosine are the Cephes polynomial in section 3, behind `/DOWN_MATH` in the C++ file, the Cargo feature `ownmath` in the Rust file, and `main_ownmath.goose`. C++ was `cl /MT /O2 /Oi /Ot /GL /arch:AVX2 /fp:precise /std:c++20` with link-time optimization, written beside the build tree so `build/Release/cube_bench.exe` stayed 27,136 bytes. Rust used `RUSTFLAGS` `target-cpu=native` and `target-feature=+crt-static`, with the target directory set outside the repo, so `target/release/cube_bench.exe` stayed 139,776 bytes. Goose was `goose build -o` of `main_ownmath.goose`, so `cube_bench.exe` stayed 240,128 bytes. The three Table 6 files do not import VCRUNTIME140.dll. The order was C++ then Rust then Goose, grid 64, 10 seconds, four seconds between languages. The error sweep was a separate C program, `/O2 /fp:precise`, stepping 0.0001 from -40 to 40 against sinf and cosf.

WASM: `wasm`. `build.bat` writes the three modules. `node run.js cpp rust goose`, with `GRID` and `SEC` set, opens one fresh Chrome profile per language and writes `build/cpp.log`, `build/rust.log`, and `build/goose.log`. Section 4 is the 10:54 pass and the watched 11:03 pass. Compressed sizes are gzip level 9 and Brotli quality 11 of those files. Figure 3 is the Chrome page after the cubes were drawing, and the renderer line in the picture names the RTX 5080. Table 10 served those same modules from 127.0.0.1 on a private port, with the first-frame clock in the page, and wrote its log outside the build directory. The three official logs are still the 11:03 pass. The 4G column is the Brotli download times eight, divided by 9,000,000. It was not a timed download. Table 14 is `wasm/Some phone test results`, one grid-16 pass and one grid-64 pass of each button. The LG Wing file is the older page. The other seven rejected the GPU timer and then recorded gl_error 0. Figure 4 is that page. Table 15 repeats the Table 10 Brotli files, the calculated 4G time, and the desktop first-frame median.

Shaded cells are the best value in that row or, in the game tables, the best value named in the caption. Two application passes, one desktop 3D game run with the shared Visual C runtime, one own-math native game run, and two desktop WASM runs show the desktop ranking. The phone category is one pass on eight phones. They are not a multi-day variance study. The launch tables add three starts each. The four figures illustrate the tests. The scores stay in the tables.
