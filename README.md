# C++, Rust, and Goose benchmark

![Rust, C++, and Goose](docs/figures/intro.jpg)

This benchmark compares C++, Rust, and Goose on four products: a database application, a native OpenGL game on Windows, that same game running as WebAssembly on this PC, and that same game running as WebAssembly on a phone.

The study is [docs/cpp-rust-and-goose.md](docs/cpp-rust-and-goose.md), which GitHub shows as a page, and [docs/cpp-rust-and-goose.pdf](docs/cpp-rust-and-goose.pdf). It was measured on 18 December 2026. Section 8 is the protocol. The paths in that section are the directories in this repository. See: winner by products in section 7 !

The same study, with the same numbers:

- Français : [docs/cpp-rust-and-goose-fr.md](docs/cpp-rust-and-goose-fr.md) et [docs/cpp-rust-and-goose-fr.pdf](docs/cpp-rust-and-goose-fr.pdf).
- Español: [docs/cpp-rust-and-goose-es.md](docs/cpp-rust-and-goose-es.md) y [docs/cpp-rust-and-goose-es.pdf](docs/cpp-rust-and-goose-es.pdf).

The instructions on this page: [Français](#user-content-francais) · [Español](#user-content-espanol).

From the study documentation, here is the verdict from Table 13:

| Product people use | What that market needs | What was measured | Winner |
|---|---|---|---|
| Single-threaded application. Tools, compilers, content pipelines, and services whose time is variable-size data on one core. | Throughput and RAM. Someone runs the program for minutes or hours. Less memory and a shorter run both save time. | Watched database: Goose 509.881 ms and 247.5 MB, Rust 967.750 ms and 694.1 MB, C++ 1,033.687 ms and 600.1 MB. Same checksum. The 11:36 pass ranked the same way. Time until main, Table 4, is about 10 to 13 ms and does not close that gap. | <img src="docs/figures/win-goose.png" alt="Goose" width="88"> |
| Native 3D game. A desktop or console title with its own window, a render thread, and an asset pipeline. Threads and an OS callback are part of the product. | A held frame time, a driver and an engine the industry already staffs, and a binary that is lost in the noise next to the assets. | All three load the shared Visual C runtime. C++ runs the frame at 219.3 fps against 211.6 for Goose and 209.1 for Rust. The GPU is tied at 2.29 ms. Executables are 27 KB, 57 KB, and 140 KB. The static Goose file, 240 KB, is not this score. Table 6, where the sine is written in the program, is a different question and is not this award. | <img src="docs/figures/win-cpp.png" alt="C++" width="88"> |
| Desktop WASM game. The same program in Chrome on this PC. The code arrives as WebAssembly, and the wait before play is part of the product. | Time to the first frame on this PC. Art dominates the download of a real game. One language still wins on code size. | On this desktop the frame rate is a tie: about 93 fps for C++ and 94 to 96 fps for Rust and Goose. Brotli download 29.5 KB for C++, 76.6 KB for Rust, and 52.3 KB for Goose. Median time to the first frame on this PC, localhost transfer removed: 428.5 ms, 407.3 ms, 464.3 ms. Plus a calculated 4G transfer at 9 Mbit/s: 454.5 ms, 475.3 ms, 511.3 ms. The 20.8 ms lead is inside the spread of the cold launches. Table 15 is this row. | <img src="docs/figures/win-cpp.png" alt="C++" width="88"> |
| Phone WASM game. The same scene in a phone browser. | A held frame rate on the study grid. The modules are the desktop files. This row does not time a phone download or a phone first frame. | Table 14, grid 64, one pass, 3,145,728 triangles. Rust leads seven phones. On the iPhone 17 Pro and the iPhone 16e, Rust is 106.77 and 96.07 fps and Goose falls to about 75. On the Galaxy S23 FE, C++ is 31.42 and Rust is 30.82. On the slower phones the three stay close. Goose is last on every grid-64 row. Grid 16 is a shorter check and is not this award. No phone returned a GPU time. | <img src="docs/figures/win-rust.png" alt="Rust" width="88"> |

## Layout

- `app/cpp`, `app/rust`, `app/goose` — the database. It does not draw.
- `game/cpp`, `game/rust`, `game/goose` — the native spinning-cube game.
- `wasm` — the same game for Chrome. It compiles `game/goose/main.goose`.

The default C++ and Rust game builds call the C runtime sine and link the shared Visual C runtime. That is the native-game result in the study. `goose build` calls the same sine and links the static C runtime. The Goose file in the study that loads the shared Visual C runtime was a second compile, described in `game/goose/README.md`. Own-math is another build of the same scene: `OWN_MATH` in C++, the `ownmath` feature in Rust, and `game/goose/main_ownmath.goose`.

## Database

Each executable takes one argument: how many orders to build. With no argument it builds 200,000 orders. That is a short check that the program runs. The scored passes passed 2,000,000, and a launch with no argument will not match the study.

The study's application compilers are MSVC 19.42.34436 with `/O2`, AVX2, and link-time codegen; rustc 1.100.0 with fat LTO and the native CPU; Goose v2026.6 at `-O2`. Generated Goose C for this program is `/O2` without AVX2 and without link-time codegen.

```
cd app\rust
$env:RUSTFLAGS="-C target-cpu=native"
cargo build --release
target\release\app_bench.exe 2000000
```

```
cd app\goose
goose build -O2 --cc msvc -o main.exe main.goose
.\main.exe 2000000
```

From an x64 developer prompt, in `app/cpp`:

```
cl /nologo /O2 /Oi /Ot /GL /arch:AVX2 /std:c++20 /EHsc /Fe:app_bench.exe main.cpp /link /LTCG psapi.lib
app_bench.exe 2000000
```

`goose` must be on `PATH`.

## Native game

Build instructions are in `game/cpp/README.md`, `game/rust/README.md`, and `game/goose/README.md`.

The cmake and cargo commands there are the shared Visual C runtime. `c_flags_msvc` in `game/goose/main.build` apply to `platform.c` only. The generated Goose fill is `/O2` without AVX2 and without link-time codegen.

No arguments means 64 cubes on a side, 262,144 cubes, for 10 seconds. The in-program sine commands are in the Rust and C++ notes and in section 8 of the PDF. Those three files are a separate pass. They do not replace the shared-runtime result.

## WebAssembly

From `wasm`, `build.bat` needs the Emscripten SDK and `goose.exe`. It looks for `%EMSDK%` and `%GOOSE%`, then for `%USERPROFILE%\tools\emsdk` and `%USERPROFILE%\tools\goose-v2026.6\goose-v2026.6-windows-x64\goose.exe`.

```
cd wasm
build.bat
node run.js cpp rust goose
```

Set `GRID` and `SEC` before `node` when the run should use another grid or length. `build.bat` writes `wasm/build`, which stays out of git. Rust has no link-time optimization across the Rust and C boundary. C++ and Goose use `-flto`.

Brotli is the compression a browser requests before it falls back to gzip. It shrinks the download. It does not change the frame rate after the module has been compiled. The study compressed the finished files after `build.bat`. `build.bat` itself does not compress them.

`wasm/phone` is the same scene for a phone, with the browser GPU-timer read fixed. Upload that whole folder to a web server. The desktop scores stay the runs already measured. `wasm/phone/README.md` has the steps.

## What stays out of git

Build directories, `target`, executables, and the generated Goose C under `game/goose/src` and `wasm/build`.

<a id="francais"></a>

## Français

Ce comparatif mesure C++, Rust et Goose sur quatre produits : une application de base de données, un jeu OpenGL natif sous Windows, ce même jeu exécuté en WebAssembly sur ce PC, et ce même jeu exécuté en WebAssembly sur un téléphone.

L'étude est [docs/cpp-rust-and-goose-fr.md](docs/cpp-rust-and-goose-fr.md), que GitHub affiche comme une page, et [docs/cpp-rust-and-goose-fr.pdf](docs/cpp-rust-and-goose-fr.pdf). Elle a été mesurée le 18 décembre 2026. La section 8 est le protocole. Les chemins de cette section sont les répertoires de ce dépôt. Voir : le gagnant par produit, section 7.

D'après la documentation de l'étude, voici le verdict du Tableau 13 :

| Produit que l'on utilise | Ce dont ce marché a besoin | Ce qui a été mesuré | Gagnant |
|---|---|---|---|
| Application monothread. Outils, compilateurs, pipelines de contenu et services dont le temps est des données à taille variable sur un seul cœur. | Débit et RAM. Quelqu'un fait tourner le programme pendant des minutes ou des heures. Moins de mémoire et une exécution plus courte font gagner du temps. | Base de données observée : Goose 509.881 ms et 247.5 MB, Rust 967.750 ms et 694.1 MB, C++ 1,033.687 ms et 600.1 MB. Même somme de contrôle. La passe de 11:36 a classé de la même façon. Le temps jusqu'à main, Tableau 4, est d'environ 10 à 13 ms et ne comble pas cet écart. | <img src="docs/figures/win-goose.png" alt="Goose" width="88"> |
| Jeu 3D natif. Un titre pour PC ou pour console avec sa propre fenêtre, un thread de rendu et un pipeline d'assets. Les threads et un rappel du système d'exploitation font partie du produit. | Un temps de frame tenu, un pilote et un moteur que l'industrie sait déjà doter en personnel, et un binaire qui se perd dans le bruit à côté des assets. | Les trois chargent le runtime Visual C partagé. C++ exécute la frame à 219.3 fps contre 211.6 pour Goose et 209.1 pour Rust. Le GPU est à égalité à 2.29 ms. Les exécutables font 27 KB, 57 KB et 140 KB. Le fichier Goose statique, 240 KB, n'est pas ce score. Le Tableau 6, où le sinus est écrit dans le programme, est une question différente et n'est pas cette attribution. | <img src="docs/figures/win-cpp.png" alt="C++" width="88"> |
| Jeu WASM sur PC. Le même programme dans Chrome sur ce PC. Le code arrive en WebAssembly, et l'attente avant de jouer fait partie du produit. | Temps jusqu'à la première frame sur ce PC. L'art domine le téléchargement d'un vrai jeu. Un langage gagne encore sur la taille du code. | Sur ce PC le FPS (images par seconde) est une égalité : environ 93 fps pour C++ et 94 à 96 fps pour Rust et Goose. Téléchargement Brotli 29.5 KB pour C++, 76.6 KB pour Rust et 52.3 KB pour Goose. Temps médian jusqu'à la première frame sur ce PC, transfert localhost retiré : 428.5 ms, 407.3 ms, 464.3 ms. Plus un transfert 4G calculé à 9 Mbit/s : 454.5 ms, 475.3 ms, 511.3 ms. L'avance de 20.8 ms est à l'intérieur de la dispersion des lancements à froid. Le Tableau 15 est cette ligne. | <img src="docs/figures/win-cpp.png" alt="C++" width="88"> |
| Jeu WASM sur téléphone. La même scène dans un navigateur de téléphone. | Un FPS (images par seconde) tenu sur la grille de l'étude. Les modules sont les fichiers sur PC. Cette ligne ne chronomètre ni un téléchargement sur téléphone ni une première frame sur téléphone. | Tableau 14, grille 64, une passe, 3,145,728 triangles. Rust mène sur sept téléphones. Sur l'iPhone 17 Pro et l'iPhone 16e, Rust est à 106.77 et 96.07 fps et Goose tombe à environ 75. Sur le Galaxy S23 FE, C++ est à 31.42 et Rust à 30.82. Sur les téléphones plus lents les trois restent proches. Goose est dernier sur chaque ligne de grille 64. La grille 16 est un contrôle plus court et n'est pas cette attribution. Aucun téléphone n'a renvoyé de temps GPU. | <img src="docs/figures/win-rust.png" alt="Rust" width="88"> |

### Disposition

- `app/cpp`, `app/rust`, `app/goose` — la base de données. Elle ne dessine pas.
- `game/cpp`, `game/rust`, `game/goose` — le jeu natif de cubes en rotation.
- `wasm` — le même jeu pour Chrome. Il compile `game/goose/main.goose`.

Les constructions par défaut de C++ et de Rust appellent le sinus du runtime C et lient le runtime Visual C partagé. C'est le résultat du jeu natif dans l'étude. `goose build` appelle le même sinus et lie le runtime C statique. Le fichier Goose de l'étude qui charge le runtime Visual C partagé est une deuxième compilation, décrite dans `game/goose/README.md`. La mathématique propre est une autre construction de la même scène : `OWN_MATH` en C++, la fonctionnalité `ownmath` en Rust, et `game/goose/main_ownmath.goose`.

### Base de données

Chaque exécutable prend un argument : combien d'ordres construire. Sans argument, il construit 200,000 ordres. C'est un contrôle court que le programme tourne. Les passes notées ont passé 2,000,000, et un lancement sans argument ne correspondra pas à l'étude.

Les compilateurs de l'application dans l'étude sont MSVC 19.42.34436 avec `/O2`, AVX2 et la génération de code à l'édition des liens ; rustc 1.100.0 avec LTO fat et le CPU natif ; Goose v2026.6 à `-O2`. Le C Goose généré pour ce programme est `/O2` sans AVX2 et sans génération de code à l'édition des liens.

```
cd app\rust
$env:RUSTFLAGS="-C target-cpu=native"
cargo build --release
target\release\app_bench.exe 2000000
```

```
cd app\goose
goose build -O2 --cc msvc -o main.exe main.goose
.\main.exe 2000000
```

Depuis une invite développeur x64, dans `app/cpp` :

```
cl /nologo /O2 /Oi /Ot /GL /arch:AVX2 /std:c++20 /EHsc /Fe:app_bench.exe main.cpp /link /LTCG psapi.lib
app_bench.exe 2000000
```

`goose` doit être sur `PATH`.

### Jeu natif

Les instructions de construction sont dans `game/cpp/README.md`, `game/rust/README.md` et `game/goose/README.md`.

Les commandes cmake et cargo qui s'y trouvent sont le runtime Visual C partagé. `c_flags_msvc` dans `game/goose/main.build` s'applique seulement à `platform.c`. Le remplissage Goose généré est `/O2` sans AVX2 et sans génération de code à l'édition des liens.

Aucun argument veut dire 64 cubes de côté, 262,144 cubes, pendant 10 secondes. Les commandes du sinus écrit dans le programme sont dans les notes Rust et C++ et dans la section 8 du PDF. Ces trois fichiers sont une passe à part. Ils ne remplacent pas le résultat au runtime partagé.

### WebAssembly

Depuis `wasm`, `build.bat` a besoin du SDK Emscripten et de `goose.exe`. Il cherche `%EMSDK%` et `%GOOSE%`, puis `%USERPROFILE%\tools\emsdk` et `%USERPROFILE%\tools\goose-v2026.6\goose-v2026.6-windows-x64\goose.exe`.

```
cd wasm
build.bat
node run.js cpp rust goose
```

Régler `GRID` et `SEC` avant `node` quand l'exécution doit utiliser une autre grille ou une autre durée. `build.bat` écrit `wasm/build`, qui reste hors de git. Rust n'a pas d'optimisation à l'édition des liens à travers la frontière Rust et C. C++ et Goose utilisent `-flto`.

Brotli est la compression qu'un navigateur demande avant de se replier sur gzip. Elle réduit le téléchargement. Elle ne change pas le FPS (images par seconde) après la compilation du module. L'étude a compressé les fichiers finis après `build.bat`. `build.bat` lui-même ne les compresse pas.

`wasm/phone` est la même scène pour un téléphone, avec la lecture du compteur GPU (timer) du navigateur corrigée. Envoyer tout ce dossier sur un serveur web. Les scores sur ce PC restent les exécutions déjà mesurées. `wasm/phone/README.md` a les étapes.

### Ce qui reste hors de git

Les répertoires de construction, `target`, les exécutables, et le C Goose généré sous `game/goose/src` et `wasm/build`.

<a id="espanol"></a>

## Español

Esta comparación mide C++, Rust y Goose en cuatro productos: una aplicación de base de datos, un juego nativo de OpenGL en Windows, ese mismo juego ejecutado como WebAssembly en este PC, y ese mismo juego ejecutado como WebAssembly en un teléfono.

El estudio es [docs/cpp-rust-and-goose-es.md](docs/cpp-rust-and-goose-es.md), que GitHub muestra como una página, y [docs/cpp-rust-and-goose-es.pdf](docs/cpp-rust-and-goose-es.pdf). Se midió el 18 de diciembre de 2026. La sección 8 es el protocolo. Las rutas de esa sección son los directorios de este repositorio. Ver: el ganador por producto, sección 7.

Según la documentación del estudio, aquí está el veredicto de la Tabla 13:

| Producto que se usa | Lo que ese mercado necesita | Lo que se midió | Ganador |
|---|---|---|---|
| Aplicación de un solo hilo. Herramientas, compiladores, canalizaciones de contenido y servicios cuyo tiempo son datos de tamaño variable en un núcleo. | Caudal de trabajo y RAM. Alguien ejecuta el programa durante minutos u horas. Menos memoria y una ejecución más corta ahorran tiempo. | Base de datos observada: Goose 509.881 ms y 247.5 MB, Rust 967.750 ms y 694.1 MB, C++ 1,033.687 ms y 600.1 MB. La misma suma de verificación. La pasada de las 11:36 quedó ordenada del mismo modo. El tiempo hasta main, Tabla 4, es de cerca de 10 a 13 ms y no cierra esa brecha. | <img src="docs/figures/win-goose.png" alt="Goose" width="88"> |
| Juego 3D nativo. Un título para PC o para consola con su propia ventana, un hilo de renderizado y una canalización de recursos. Los hilos y un callback del sistema operativo forman parte del producto. | Un tiempo de frame sostenido, un controlador y un motor para los que la industria ya tiene personal, y un binario que se pierde en el ruido al lado de los recursos. | Los tres cargan el runtime compartido de Visual C. C++ ejecuta la frame a 219.3 fps frente a 211.6 de Goose y 209.1 de Rust. La GPU empata en 2.29 ms. Los ejecutables son de 27 KB, 57 KB y 140 KB. El archivo estático de Goose, de 240 KB, no es esta puntuación. La Tabla 6, donde el seno está escrito en el programa, es una pregunta distinta y no es este premio. | <img src="docs/figures/win-cpp.png" alt="C++" width="88"> |
| Juego WASM en la PC. El mismo programa en Chrome en este PC. El código llega como WebAssembly, y la espera antes de jugar forma parte del producto. | Tiempo hasta la primera frame en este PC. El arte domina la descarga de un juego real. Un lenguaje sigue ganando en el tamaño del código. | En esta PC el FPS (cuadros por segundo) es un empate: cerca de 93 fps para C++ y de 94 a 96 fps para Rust y Goose. Descarga Brotli de 29.5 KB para C++, 76.6 KB para Rust y 52.3 KB para Goose. Tiempo mediano hasta la primera frame en este PC, con la transferencia por localhost eliminada: 428.5 ms, 407.3 ms, 464.3 ms. Más una transferencia 4G calculada a 9 Mbit/s: 454.5 ms, 475.3 ms, 511.3 ms. La ventaja de 20.8 ms queda dentro de la dispersión de los arranques en frío. La Tabla 15 es esta fila. | <img src="docs/figures/win-cpp.png" alt="C++" width="88"> |
| Juego WASM de teléfono. La misma escena en un navegador de teléfono. | Un FPS (cuadros por segundo) sostenido en la cuadrícula del estudio. Los módulos son los archivos de la PC. Esta fila no cronometra una descarga en el teléfono ni una primera frame en el teléfono. | Tabla 14, cuadrícula 64, una pasada, 3,145,728 triángulos. Rust lidera en siete teléfonos. En el iPhone 17 Pro y en el iPhone 16e, Rust está en 106.77 y 96.07 fps y Goose cae a cerca de 75. En el Galaxy S23 FE, C++ está en 31.42 y Rust en 30.82. En los teléfonos más lentos los tres se mantienen cerca. Goose queda último en cada fila de cuadrícula 64. La cuadrícula 16 es una comprobación más corta y no es este premio. Ningún teléfono devolvió un tiempo de GPU. | <img src="docs/figures/win-rust.png" alt="Rust" width="88"> |

### Disposición

- `app/cpp`, `app/rust`, `app/goose` — la base de datos. No dibuja.
- `game/cpp`, `game/rust`, `game/goose` — el juego nativo de cubos que giran.
- `wasm` — el mismo juego para Chrome. Compila `game/goose/main.goose`.

Las compilaciones por defecto de C++ y de Rust llaman al seno del runtime de C y enlazan el runtime compartido de Visual C. Ese es el resultado del juego nativo en el estudio. `goose build` llama al mismo seno y enlaza el runtime estático de C. El archivo Goose del estudio que carga el runtime compartido de Visual C fue una segunda compilación, descrita en `game/goose/README.md`. La matemática propia es otra compilación de la misma escena: `OWN_MATH` en C++, la función `ownmath` en Rust, y `game/goose/main_ownmath.goose`.

### Base de datos

Cada ejecutable toma un argumento: cuántas órdenes construir. Sin argumento construye 200,000 órdenes. Es una comprobación corta de que el programa corre. Las pasadas puntuadas pasaron 2,000,000, y un arranque sin argumento no coincidirá con el estudio.

Los compiladores de la aplicación en el estudio son MSVC 19.42.34436 con `/O2`, AVX2 y generación de código en el enlace; rustc 1.100.0 con LTO fat y la CPU nativa; Goose v2026.6 en `-O2`. El C de Goose generado para este programa es `/O2` sin AVX2 y sin generación de código en el enlace.

```
cd app\rust
$env:RUSTFLAGS="-C target-cpu=native"
cargo build --release
target\release\app_bench.exe 2000000
```

```
cd app\goose
goose build -O2 --cc msvc -o main.exe main.goose
.\main.exe 2000000
```

Desde un símbolo del sistema de desarrollador x64, en `app/cpp`:

```
cl /nologo /O2 /Oi /Ot /GL /arch:AVX2 /std:c++20 /EHsc /Fe:app_bench.exe main.cpp /link /LTCG psapi.lib
app_bench.exe 2000000
```

`goose` tiene que estar en `PATH`.

### Juego nativo

Las instrucciones de compilación están en `game/cpp/README.md`, `game/rust/README.md` y `game/goose/README.md`.

Los comandos de cmake y de cargo que están ahí son el runtime compartido de Visual C. `c_flags_msvc` en `game/goose/main.build` se aplica solo a `platform.c`. El llenado generado de Goose es `/O2` sin AVX2 y sin generación de código en el enlace.

Ningún argumento significa 64 cubos de lado, 262,144 cubos, durante 10 segundos. Los comandos del seno escrito en el programa están en las notas de Rust y de C++ y en la sección 8 del PDF. Esos tres archivos son una pasada aparte. No reemplazan el resultado del runtime compartido.

### WebAssembly

Desde `wasm`, `build.bat` necesita el SDK de Emscripten y `goose.exe`. Busca `%EMSDK%` y `%GOOSE%`, luego `%USERPROFILE%\tools\emsdk` y `%USERPROFILE%\tools\goose-v2026.6\goose-v2026.6-windows-x64\goose.exe`.

```
cd wasm
build.bat
node run.js cpp rust goose
```

Hay que definir `GRID` y `SEC` antes de `node` cuando la ejecución debe usar otra cuadrícula u otra duración. `build.bat` escribe `wasm/build`, que queda fuera de git. Rust no tiene optimización en el enlace a través de la frontera entre Rust y C. C++ y Goose usan `-flto`.

Brotli es la compresión que un navegador pide antes de volver a gzip. Achica la descarga. No cambia el FPS (cuadros por segundo) después de que el módulo se compiló. El estudio comprimió los archivos terminados después de `build.bat`. `build.bat` mismo no los comprime.

`wasm/phone` es la misma escena para un teléfono, con la lectura del contador de GPU (timer) del navegador corregida. Hay que subir toda esa carpeta a un servidor web. Las puntuaciones en esta PC siguen siendo las ejecuciones ya medidas. `wasm/phone/README.md` tiene los pasos.

### Lo que queda fuera de git

Los directorios de compilación, `target`, los ejecutables, y el C de Goose generado bajo `game/goose/src` y `wasm/build`.
