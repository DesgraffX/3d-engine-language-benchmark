# Phone page

Upload this whole folder to any web host. Open `index.html` in Chrome over HTTP or HTTPS. Opening the files from disk will not run the modules.

The folder contains the three WebAssembly games, plus a page that prints the phone's browser, screen, core count, and GPU name. The scene and the frame clock match the desktop browser build. This copy reads the browser GPU timer without the call that a phone records as an invalid enum. The desktop tables remain the runs already measured on the PC. The short links use grid 16 for 4 seconds. The study links use 64 cubes on a side for 10 seconds, the same grid and length as the desktop tables. The picture is drawn at 1280 by 720 and scaled to the screen. When a run finishes, the page prints a `BENCH` line. This page does not record GPU power.

Apache can use the included `.htaccess`, which marks `.wasm` as `application/wasm`. On nginx, the type line is `application/wasm wasm;`.

Grid 64 does not yield to the browser while it runs. A phone may say the page is not responding. Start with the short check. The browser needs WebGL2 and WebAssembly SIMD.

A result from this page is a run on that phone. The tables in `docs/cpp-rust-and-goose.pdf` were measured on the desktop described there.
