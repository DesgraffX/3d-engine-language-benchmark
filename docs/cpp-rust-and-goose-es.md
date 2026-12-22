# UNA COMPARACIÓN PARA CUATRO CLASES DE PRODUCTO CON:

# C++, Rust y Goose.

![Rust, C++ y Goose](figures/intro.jpg)

Este documento es una comparación de rendimiento para cuatro productos: una aplicación que lleva una base de datos, un juego 3D para PC, un WebAssembly en este PC, y el mismo juego WebAssembly en un teléfono. Las puntuaciones en la PC de este documento se midieron en un solo equipo con Windows. La sección 6 es la categoría de teléfono, y la sección 7 tiene los resultados finales.

Soy David Deschenes. Trabajo como artista técnico (cw) en Meta, y programo mi motor 3D los fines de semana desde hace unos años. Llevo más de veinte años trabajando con tecnología 3D en tiempo real: programador principal del motor Decoy3D y director del Institut Desgraff. Fui programador sénior de motores en Felix & Paul (FnP), Technicolor y Ford, y he dado clases en Cestar College y en el Grasset Institute. El historial más extenso está en [linkedin.com/in/david-deschenes-a31a143](https://linkedin.com/in/david-deschenes-a31a143). Sentía curiosidad por medir el rendimiento de C++, Rust y Goose por ese motor y porque trabajo en la industria. Quería compartir el trabajo con otros desarrolladores. Este documento fue traducido por una IA. Agradezco los comentarios constructivos y las revisiones en el repositorio.

Wouter van Oortmerssen diseñó Goose: el lenguaje, el diseño del compilador y los estándares de codificación. Claude Fable implementó el compilador y escribió las pruebas de rendimiento, los ejemplos y la documentación a partir de ese diseño. Esa división es la línea de autores en el repositorio de Goose. Van Oortmerssen también diseñó Lobster y FlatBuffers, y es el autor de Amiga E, FALSE y el motor Cube. En Google trabajó en herramientas de WebAssembly para el equipo de V8, entre ellas el backend de LLVM, WABT, Binaryen y la herramienta wasm-decompile. En octubre de 2020 el WebAssembly Community Group lo nombró champion de Memory64, la extensión de memoria de 64 bits, y él la implementó en esas herramientas. No es el autor de WebAssembly en sí. El formato original fue un diseño conjunto de ingenieros de Mozilla, Google, Microsoft y Apple. El artículo de 2017 que lo presenta nombra a Luke Wagner, Andreas Rossberg, Ben Titzer, JF Bastien, Alon Zakai, Andreas Haas, Derek Schuff, Dan Gohman y Michael Holman.

Este estudio demuestra qué lenguaje encaja con cuatro productos que el mercado realmente distribuye. Una aplicación, aquí, emplea su tiempo en construir, recorrer y liberar datos de tamaño variable. Un programa de juego nativo emplea su tiempo en escribir 262,144 matrices de rotación y entregarlas a la GPU. Un juego WASM para PC es ese mismo programa, compilado por una sola cadena de herramientas y descargado antes de la primera frame en este PC. Un juego WASM de teléfono es ese mismo módulo abierto en un teléfono, donde la medición es el FPS (cuadros por segundo) de la cuadrícula del estudio. Las cuatro cargas de trabajo exponen cosas distintas, y el lenguaje ganador cambia con el tipo de producto.

## Este equipo

Puntuaciones en esta PC.

| | Procesador | Gráficos | Memoria | Sistema |
|---|---|---|---|---|
| | Intel Core i9-14900KF | NVIDIA GeForce RTX 5080 | 192 GB DDR5-5333 | Windows 11 Pro |
| | 24 núcleos, 32 hilos | 16 GB, controlador 617.42 | 4 x 48 GB Kingston | 64 bits |

La aplicación de contabilidad no dibuja en 3D. El juego para PC y el juego de navegador usan la GPU. Las pruebas de la aplicación se ejecutaron el 18 de diciembre de 2026, una tras otra. Las Figuras 1, 2 y 3 son capturas de las pruebas en esta PC mientras se ejecutaban en este PC. La Figura 4 es la página del teléfono.

## 1. Qué mide cada modo

La aplicación es una sola base de datos, escrita una vez en cada lenguaje, cada uno en su estilo optimizado ordinario. La aplicación de juego es una sola escena de cubos que giran. El programa en modo navegador es otra vez esa escena, bajo un solo compilador de WebAssembly.

**Tabla 1.** Tres cargas de trabajo en un equipo. La categoría de teléfono es la sección 6, así que no es una columna de esta tabla. Los resultados completos están en la sección 7.

| | Aplicación | Juego nativo | Juego WASM |
|---|---|---|---|
| Carga de trabajo | Dos millones de órdenes. Nombres y listas de artículos de tamaño variable, luego un diccionario por cliente y por sku. | 262,144 cubos que giran, 3,145,728 triángulos. OpenGL 4.5, 1280 x 720, vsync desactivado. Una escritura de las matrices de 4x4 por frame, luego una subida de 16 MB. | Los mismos cubos, los mismos 3,145,728 triángulos y la misma escritura de las matrices, dibujados con WebGL2 en Chrome. Vsync desactivado. El navegador descarga el módulo antes de la ejecución. |
| Máquina | Este PC. La GPU está ociosa. El reloj está dentro del proceso y cubre la construcción, la agregación, la suma de verificación y la liberación. | Este PC y esta GPU. Una ejecución de cada programa, en el orden C++, Rust, Goose, con una pausa entre ellos. Los tres cargan VCRUNTIME140.dll. | Este PC, a través de Chrome y ANGLE sobre Direct3D 11. Renderizado por hardware, confirmado en cada registro. |
| Compilador | MSVC 19.42.34436, /O2, AVX2, generación de código en tiempo de enlace. rustc 1.100.0, fat LTO, CPU nativa. Goose v2026.6 con -O2. El C generado de Goose es /O2 sin AVX2 y sin generación de código en tiempo de enlace. | MSVC 19.42, /O2, AVX2, generación de código en tiempo de enlace para C++. rustc 1.100.0, fat LTO, CPU nativa, panic abort. Goose v2026.6 con -O2, luego los mismos tres archivos otra vez con /MD para que el runtime de C coincida con C++ y Rust. | Emscripten 7.0.5. Los tres con -O3 -msimd128. C++ y Goose también con -flto. Rust no tiene optimización en tiempo de enlace a través de la frontera Rust/C. El interruptor fast-math se dejó apagado para que las matrices sigan siendo comparables. |
| Puntuación | Dos pasadas. Cada pasada descarta dos calentamientos y conserva el mejor de los tres siguientes. La puntuación de la tabla de premios es la pasada observada en una ventana de consola a las 11:40. La pasada de las 11:36 se informa al lado. | Calentar 2 segundos, medir 10 segundos. CPU mientras se escriben las matrices, frame completa, contador de GPU (timer), FPS, CPU del proceso, uso de GPU, potencia de GPU, tamaño del ejecutable. La Tabla 5 es la pasada en la que los tres comparten el runtime dinámico de Visual C. La Tabla 6 es una segunda pasada de 10 segundos: el seno está escrito en cada lenguaje, y esos archivos no importan VCRUNTIME140.dll. El premio del producto usa la Tabla 5. | Dos pasadas separadas de la misma medición de 10 segundos, de nuevo C++ luego Rust luego Goose. La segunda pasada es la observada en pantalla. El tiempo hasta la primera frame se mide en los mismos módulos, en la Tabla 10. La descarga del teléfono allí es un cálculo de 4G, porque se quitó la transferencia por localhost. |

## 2. Modo aplicación

El programa construye una base de datos a partir de un flujo xorshift32, semilla 305419896, y luego recorre la base de datos en orden. El argumento es el número de órdenes. Si se omite, construye 200,000 órdenes, una comprobación breve de que el programa se ejecuta. Las dos pasadas oficiales pasaron 2,000,000, y esos son los tiempos de abajo. Hay 20,000 ids de cliente y 5,000 ids de sku. Cada orden tiene de 1 a 8 artículos. Un nombre de cliente tiene de 4 a 11 letras, una codificación base-26 del id de cliente, de modo que los 20,000 ids siguen siendo distintos. Un sku tiene de 4 a 8 letras, una s seguida de una codificación base-26 del id de sku, de modo que los 5,000 ids siguen siendo distintos. La cantidad va de 1 a 20 y el precio va de 50 a 20,049 centavos.

La segunda pasada mezcla cada id de orden, cada nombre, cada cantidad y cada precio en una sola suma de verificación FNV-1a de 64 bits, en el orden de la base de datos, y totaliza órdenes, artículos y centavos por cliente y por sku. El cliente ganador y el sku ganador son los que tienen más centavos, y un empate se resuelve a favor del nombre lexicográficamente menor. El orden de iteración del mapa no forma parte de la suma de verificación.

Cada proceso, de calentamiento y medido, imprimió la misma línea: orders 2000000, items 9004025, grand cents 949976039071, customers 20000, skus 5000, top customer zicaa at 70549564 cents, top sku snfeaa at 210598904 cents, FNV 17276597071896359801. Los tres lenguajes hicieron el mismo trabajo.

**Figura 1.** La prueba de la base de datos en este PC. Una ejecución en vivo de C++, Rust y Goose con 2,000,000 órdenes. Una sola ejecución varía unos pocos por ciento. Las pasadas puntuadas son las Tablas 2 y 3.

![Figura 1. La prueba de la base de datos en este PC.](figures/figure-1-order-book.png)

C++ reserva el vector de datos y los dos mapas. Los nombres son lo bastante cortos como para vivir dentro del objeto std::string, y las claves del mapa son vistas hacia esas cadenas. Rust reserva del mismo modo. Cada nombre de Rust es su propia asignación en el heap, y las claves del mapa son préstamos de esas cadenas. Goose guarda cada orden como un solo registro de tamaño variable, letras y artículos en línea, sobre un arreglo que solo crece. Sus diccionarios están reservados para 20,000 y 5,000 entradas, y las claves son rebanadas de la base de datos. Los programas de C++ y de Rust usan sus bibliotecas estándar. Una arena escrita a mano, por separado, no formó parte de esta ejecución. Goose también compila un pequeño archivo de C junto al programa generado, y ese archivo solo lee el pico de memoria. El C generado de Goose es la compilación optimizada ordinaria del compilador.

El reloj empieza antes de que se construya la base de datos y se detiene después de que la base de datos se libera. La línea BENCH queda fuera de ese reloj. El pico es la mayor cantidad de RAM que el proceso usó de verdad. El número se lee después de liberar la base de datos, y esa liberación no borra el pico. Goose pide a Windows un bloque grande de memoria para sus datos. Ese pedido no es RAM en uso. El pico de abajo es la RAM realmente usada, tomada del mismo contador de Windows en los tres programas.

**Tabla 2.** Pasada observada, ventana de consola, 11:40. Dos calentamientos descartados. El mejor valor de cada fila está marcado.

| | C++ | Rust | Goose |
|---|---:|---:|---:|
| Ejecución medida 3, ms | 1050.774 | 967.750 | **514.833** |
| Ejecución medida 4, ms | 1033.687 | 977.077 | **509.881** |
| Ejecución medida 5, ms | 1051.935 | 971.175 | **525.343** |
| Mejor de las tres, ms | 1033.687 | 967.750 | **509.881** |
| Bytes pico en esa mejor ejecución | 600,076,288 | 694,050,816 | **247,513,088** |
| Pico, millones de bytes | 600.1 | 694.1 | **247.5** |
| Ejecutable, bytes | 264,192 | **160,768** | 179,712 |

**Tabla 3.** Pasada anterior, 11:36, el mismo protocolo, antes de la ventana de consola. La misma suma de verificación.

| | C++ | Rust | Goose |
|---|---:|---:|---:|
| Mejor de tres, ms | 1091.496 | 912.925 | **508.809** |
| Bytes pico en esa mejor ejecución | 600,080,384 | 693,780,480 | **247,517,184** |
| Pico, millones de bytes | 600.1 | 693.8 | **247.5** |

Goose es el primero en tiempo y el primero en memoria en ambas pasadas. En la pasada observada los mejores tiempos son 509.881 ms, 967.750 ms y 1,033.687 ms, así que Goose tiene 2.03 veces la velocidad de C++ y 1.90 veces la velocidad de Rust. El pico de RAM es 247.5 MB para Goose, 600.1 MB para C++ y 694.1 MB para Rust. C++ usa 2.42 veces la memoria de Goose, y Rust usa 2.80 veces la de Goose. En la pasada anterior las razones de tiempo fueron 2.15 y 1.79, y las razones de memoria fueron las mismas 2.42 y 2.80. Dentro de las ejecuciones medidas observadas, C++ se movió un 1.8 por ciento desde su mejor hasta su más lenta, Rust se movió un 1.0 por ciento y Goose se movió un 3.0 por ciento. Entre las dos pasadas, el mejor de C++ pasó de 1,091 ms a 1,034 ms y el mejor de Rust pasó de 913 ms a 968 ms. Goose se mantuvo en 509 ms. La ejecución observada más lenta de Goose, 525 ms, sigue muy por delante de la ejecución más rápida de Rust en esa pasada.

El orden por memoria y el orden por tiempo no son el mismo orden. Goose, luego C++, luego Rust es el orden por memoria. Goose, luego Rust, luego C++ es el orden por tiempo. C++ guarda estos nombres cortos dentro del objeto string, así que asigna menos que Rust. Rust, aun así, termina la base de datos antes que ese C++. Goose guarda el nombre en el propio registro, que es la disposición que este programa está hecho para exponer. Los tamaños de los ejecutables son todos pequeños. Rust es el más pequeño de los tres binarios de la aplicación, luego Goose, luego C++.

La Tabla 4 es el arranque, medido aparte de la base de datos. El reloj corre desde la creación del proceso hasta que el programa imprime que ha entrado en main, y se detiene antes de que empiece la base de datos. La aplicación no dibuja, así que esto es el tiempo hasta que el programa está en ejecución, no el tiempo hasta una pantalla. Cada lenguaje se inició tres veces con un número de órdenes de uno. El primer arranque de cada archivo recién compilado fue el lento. Los dos arranques siguientes alcanzaron main en unos 8 a 13 ms. No se añade una descarga. Estos programas ya están en la máquina. La transferencia 4G, más adelante en este estudio, es solo para el juego WebAssembly.

**Tabla 4.** Tiempo hasta que la aplicación está en ejecución. El valor más bajo de cada fila está marcado. El reloj se detiene en la primera línea de main, antes de la base de datos. Las Tablas 2 y 3 siguen siendo la base de datos puntuada.

| | C++ | Rust | Goose |
|---|---:|---:|---:|
| Entrada a main, arranque 1, ms | 34.8 | **24.8** | 59.1 |
| Entrada a main, arranque 2, ms | 10.3 | 13.0 | **8.4** |
| Entrada a main, arranque 3, ms | 11.8 | 11.3 | **10.4** |
| Mediana de entrada a main, ms | 11.8 | 13.0 | **10.4** |

## 3. Juego 3D para PC

Cada lenguaje ejecuta el mismo programa. Una cuadrícula de 64 x 64 x 64 cubos gira en su sitio. Cada cubo tiene 6 caras, y cada cara tiene 2 triángulos, así que un cubo son 12 triángulos. La cuadrícula 64 dibuja 3,145,728 triángulos por frame. La cuadrícula 16, usada como comprobación del teléfono, son 4,096 cubos y 49,152 triángulos. La separación es 1.25 y la escala del cubo es 0.45. La cámara, la perspectiva de 50 grados, la prueba de profundidad, el descarte de caras traseras, el color de borrado, la malla y la iluminación son la misma especificación en los tres programas. Cada frame escribe una matriz de 4x4 por cubo, 1,048,576 llamadas a seno y a coseno, luego sube 16,777,216 bytes a la GPU y dibuja. La ventana y el contexto de OpenGL de Goose viven en un archivo de C, porque Goose no tiene punteros a función y no puede ser un procedimiento de ventana de Win32. El bucle de matrices, en sí, es Goose.

**Figura 2.** El juego nativo en este PC. La ventana de C++, con la cuadrícula de 64 al cubo en pantalla. Rust y Goose abren esta misma escena.

![Figura 2. El juego nativo en este PC.](figures/figure-2-native-game.png)

La pasada en la que los tres programas cargan el mismo runtime compartido de Visual C se ejecutó en la tarde del 18 de diciembre de 2026: C++, luego Rust, luego Goose, con una pausa entre ellos. Cada uno se calentó durante 2 segundos y se midió durante 10 segundos. Los tres ejecutables importan VCRUNTIME140.dll y el Universal CRT, así que el seno y el coseno salen de la misma biblioteca matemática compartida. C++ y Rust ya estaban enlazados así. La compilación ordinaria de Goose con MSVC pide el runtime estático de C, y ese archivo no importa VCRUNTIME140.dll. Para esta pasada, el C generado, el runtime de Goose y platform.c se volvieron a compilar con /MD y se enlazaron al runtime compartido. Las matrices CHECK coincidieron entre los tres lenguajes, incluida la traslación de la cuadrícula 64 de -39.375. El píxel central fue 160, 70, 27 para C++ y Rust y 161, 71, 27 para Goose. Los conteos de oclusión fueron 8,116,936, 8,116,921 y 8,116,979, y el error de GL fue 0. El ejecutable de Goose de la mañana, el enlace estático, tenía 240,128 bytes y su frame de 10 segundos fue de 205.90 fps. Esa ejecución no está en la Tabla 5, porque el runtime de C no era la misma dependencia.

**Tabla 5.** Programa de juego nativo, una ejecución de 10 segundos cada uno, runtime dinámico de Visual C en los tres. Las celdas sombreadas son el mejor FPS (cuadros por segundo) y el ejecutable más pequeño. El tiempo de GPU es una consulta del contador (timer) leída dos frames más tarde. La CPU del proceso es una parte de un núcleo. El uso y la potencia de la GPU son muestras de nvidia-smi tomadas mientras la GPU estaba en el 15 por ciento o por encima.

| Lenguaje | FPS | Actualización de CPU ms | Frame de CPU ms | ms de GPU | CPU del proceso | Uso de GPU | Potencia de GPU | Ejecutable |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| C++ | **219.31** | 4.538 | 4.559 | 2.294 | 126.5% | 64% | 76.8 W | **27,136** |
| Rust | 209.13 | 4.759 | 4.781 | 2.294 | 125.7% | 60% | 76.1 W | 139,776 |
| Goose | 211.62 | 4.703 | 4.725 | 2.295 | 127.0% | 62% | 75.9 W | 57,344 |

La tarjeta gráfica termina en 2.29 ms en los tres, mientras el programa todavía escribe las matrices. El orden del FPS (cuadros por segundo) es el orden del tiempo que se pasa escribiendo las matrices: C++ 4.538 ms, Goose 4.703 ms, Rust 4.759 ms, una dispersión de cerca del cinco por ciento. C++ gana porque MSVC, con AVX2 y optimización en tiempo de enlace, mantiene el bucle en registros. El C generado de Goose es un bucle SSE2 que vuelve a cargar sus punteros de pila desde globales. Rust usa instrucciones AVX, y se vuelve más lento donde esas instrucciones se encuentran con las llamadas al seno y al coseno. Esas llamadas ahora entran en la misma biblioteca matemática compartida en los tres, así que la brecha que queda es el bucle, no una copia privada del runtime de C. Quitar la GPU de este bucle dejaría al mismo ganador. Un juego que se distribuye también construye y libera datos de tamaño variable. Ese trabajo es la base de datos de la sección 2, en este mismo PC, y lo gana Goose. La frame cronometrada aquí es el tiempo que se pasa escribiendo las matrices, y C++ gana ese trabajo.

Mire la columna Ejecutable de la Tabla 5. Esos tres archivos cargan VCRUNTIME140.dll. C++ tiene 27 KB. Goose, compilado de la misma forma, tiene 57 KB y todavía lleva el runtime del lenguaje Goose. Rust tiene 140 KB. El archivo de Goose de la mañana contenía el runtime de C y la biblioteca matemática, y por eso ese archivo tenía 240 KB. Al lado de las texturas y del audio, los tres son pequeños. Estos tamaños son los binarios del juego. Los binarios de la base de datos de la Tabla 2 son otra compilación.

La Tabla 5 mide los tres lenguajes que llaman a la misma función seno de la biblioteca de C. Una segunda pasada, la misma tarde, pregunta qué pasa cuando cada lenguaje escribe su propio seno. La escena no cambia: la misma cuadrícula, los mismos dos ángulos por cubo y las mismas cuatro evaluaciones. La función cambia. Cada lenguaje calcula el seno y el coseno con una reducción de Cody-Waite y el polinomio de precisión simple de Cephes, las mismas constantes y los mismos paréntesis. La reducción multiplica por 4/pi, trunca hacia cero, limpia el bit bajo después de sumar uno y resta una descomposición de pi/4 en tres constantes cuyo término principal, 0.78515625, es exacto en f32. El polinomio es el minimax de Cephes sobre el argumento reducido. No hay tabla de búsqueda. No se pasó el interruptor fast-math, y el archivo de C++ se compiló con /fp:precise. No se usó un seno y un coseno fusionados, que habrían reducido cada ángulo una sola vez, así que el bucle sigue haciendo cuatro llamadas.

Ese polinomio se comparó con el seno y el coseno de Microsoft en cada 0.0001 radián desde -40 hasta 40, lo que cubre esta escena. El mayor error absoluto fue 5.960e-8. El seno se mantuvo dentro de 1 ulp de la función de la biblioteca y el coseno dentro de 2. En tiempo = 1 segundo, las matrices CHECK impresas de los tres programas de matemática propia coinciden entre sí hasta ocho decimales, en cada elemento del cubo 0 y del cubo 1, incluida la traslación -39.375. Un error de cerca de 6e-8 puede mover un último dígito impreso respecto de la Tabla 5. La traslación es la posición en la cuadrícula, así que es -39.375 en ambas pasadas. El píxel central fue 160, 70, 27 para C++ y Rust y 161, 71, 28 para Goose. Los conteos de oclusión fueron 8,116,901, 8,116,216 y 8,116,942. El error de GL fue 0.

Los tres archivos puntuados no importan VCRUNTIME140.dll. C++ se compiló con /MT, con /O2 /Oi /Ot /GL /arch:AVX2 /fp:precise y optimización en tiempo de enlace, hacia un archivo separado, así que el ejecutable de la Tabla 5 se mantuvo en 27,136 bytes. Rust fue el perfil release con target-cpu=native y crt-static, en un directorio target separado, así que su ejecutable de la Tabla 5 se mantuvo en 139,776 bytes. Goose fue una compilación goose ordinaria de main_ownmath.goose, que enlaza el runtime estático de C, y cube_bench.exe se mantuvo como el archivo de la mañana, de 240,128 bytes. dumpbin /DEPENDENTS enumera OPENGL32, USER32, GDI32 y KERNEL32 para los tres. El archivo de Rust también enumera ntdll y api-ms-win-core-synch. Ninguno enumera VCRUNTIME140.dll. Escribir las matrices no llama al seno de la biblioteca. El arranque, la ventana, printf y la única raíz cuadrada de la cámara siguen usando la biblioteca estática de C. Esta escritura de las matrices ya no le pide un seno a esa biblioteca. Los archivos tienen 171,008 bytes, 290,304 bytes y 236,032 bytes.

La pasada usó el protocolo de la Tabla 5: C++, luego Rust, luego Goose, cuatro segundos entre ellos, cuadrícula 64, dos segundos de calentamiento, diez segundos medidos. Las muestras de GPU son de nvidia-smi mientras la GPU estaba en el 15 por ciento o por encima: 39, 40 y 39 muestras. Los promedios de esas muestras son 72.0 por ciento y 80.7 W, 95.4 por ciento y 88.0 W, y 26.5 por ciento y 53.2 W. La tabla muestra 72, 95 y 26.

**Tabla 6.** El mismo programa nativo, con el seno y el coseno escritos en cada lenguaje y sin importación de VCRUNTIME140.dll. Una ejecución de 10 segundos cada uno, el mismo orden y el mismo calentamiento que la Tabla 5. Están marcados el mejor FPS (cuadros por segundo) y el ejecutable más pequeño. Esta tabla no reemplaza a la Tabla 5.

| Lenguaje | FPS | Actualización de CPU ms | Frame de CPU ms | ms de GPU | CPU del proceso | Uso de GPU | Potencia de GPU | Ejecutable |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| C++ | 250.23 | 3.971 | 3.996 | 2.294 | 127.3% | 72% | 80.7 W | **171,008** |
| Rust | **336.54** | 2.155 | 2.971 | 2.312 | 115.6% | 95% | 88.0 W | 290,304 |
| Goose | 86.65 | 11.506 | 11.541 | 2.299 | 110.7% | 26% | 53.2 W | 236,032 |

La actualización de matrices de Rust bajó de 4.759 ms en la Tabla 5 a 2.155 ms. La frame, de 2.971 ms, ahora queda cerca de la consulta de GPU de 2.312 ms, y la GPU estuvo ocupada al 95 por ciento y a 88.0 W. C++ pasó de 4.538 ms a 3.971 ms, y el tiempo de frame sigue siendo el tiempo que se pasa escribiendo las matrices. Goose se movió al revés, de 4.703 ms y 211.62 fps con el seno compartido a 11.506 ms y 86.65 fps con el polinomio escrito en Goose. La GPU esperó, al 26 por ciento y a 53.2 W. El desensamblado del polinomio es vmulss escalar en el archivo de C++ y vmulps empaquetado, incluidas multiplicaciones de 256 bits, en el archivo de Rust. Ambos archivos también contienen multiplicaciones-suma fusionadas escalares de double. Esas instrucciones están en la biblioteca de C enlazada de forma estática. Las multiplicaciones del polinomio propiamente dichas son las operaciones vmulss y vmulps, y no se pasó el interruptor fast-math.

Los tres programas siguen los mismos pasos en el código fuente, y las matrices impresas que sirven para comprobarlas son las mismas. Goose calculó por tanto las mismas matrices, con los decimales que se imprimen. El generador de código se quedó más lento. Goose rebaja el cast truncante mediante gs_f2iwrap, una prueba de rango y luego una conversión, y el código de matrices generado sigue recargando los globales de su pila de datos. C++ y Rust rebajan ese cast a una sola conversión truncante y luego insertan la aritmética en línea. Un juego de Goose que pueda llamar a la biblioteca de C debería seguir llamándola: la Tabla 5 es ese programa, y es el Goose más rápido por cerca de 2.4 veces en esta escritura de las matrices. La Tabla 6 no es una razón para quitar la biblioteca matemática de la plataforma de un juego que se distribuye. Es el costo de este polinomio cuando cada compilador se deja en su configuración ordinaria de release.

La Tabla 7 mide cuánto se espera antes de que el juego nativo muestre su primera imagen. Fue una ejecución corta aparte, hecha por la mañana. Una impresión se ejecutó justo después del primer SwapBuffers, y un reloj externo corrió desde la creación del proceso hasta esa línea. La cuadrícula era la misma escena de 64 al cubo. La ejecución luego midió durante 1 segundo y salió, así que no reemplaza a la Tabla 5 ni a la Tabla 6. El primer arranque de cada archivo tardó más que los dos siguientes. Los arranques en caliente quedan entre 144 y 156 ms, y las medianas se separan por cerca de 10 ms. C++ y Rust ya cargaban VCRUNTIME140.dll. Los arranques de Goose de esta tabla son el archivo de runtime estático, así que no son el ejecutable de la Tabla 5, el que carga el runtime compartido de Visual C y no son el polinomio de la Tabla 6. No se volvió a medir el tiempo hasta la primera imagen. No se añade una descarga.

**Tabla 7.** Tiempo hasta que el juego nativo muestra su primera imagen, binarios de la mañana. El valor más bajo de cada fila está marcado. La columna de Goose es el runtime estático de C, 240,128 bytes. La Tabla 5 es la puntuación de 10 segundos con el runtime compartido de Visual C. A la Tabla 6 no se le dio un reloj nuevo para la primera imagen.

| | C++ | Rust | Goose |
|---|---:|---:|---:|
| Primera imagen, arranque 1, ms | 185.3 | **172.6** | 199.3 |
| Primera imagen, arranque 2, ms | **144.3** | 155.4 | 144.5 |
| Primera imagen, arranque 3, ms | **144.6** | 150.2 | 148.9 |
| Mediana de la primera imagen, ms | **144.6** | 155.4 | 148.9 |

## 4. Modo juego WASM en la PC

Los tres programas se compilaron otra vez, esta vez a WebAssembly, y se ejecutaron en Chrome uno después de otro. Cada programa emplea su tiempo en escribir las matrices de rotación de los cubos. Una plataforma de C compartida crea el contexto de WebGL2, la malla, la cámara y los shaders. Los lenguajes difieren solo en ese trabajo sobre las matrices y en el runtime que trae cada compilador. El bucle es un main bloqueante, no un callback al ritmo del refresco, así que el refresco del monitor no limita a los tres programas a la misma tasa. AVX no existe en este destino. Cada lenguaje obtiene SIMD de 128 bits. Eso quita la ventaja que la ruta AVX2 de MSVC tenía en la ejecución nativa, y es la comparación justa con el navegador del teléfono: un teléfono compilaría este WASM, no el binario nativo de Windows.

Chrome informó el renderizador como ANGLE sobre la NVIDIA GeForce RTX 5080, Direct3D 11, en cada registro. Las matrices CHECK coinciden entre los tres lenguajes hasta ocho cifras decimales, incluida la traslación de la cuadrícula 64 de -39.375, y el error de GL es 0. Dos cosas que tiene la tabla nativa, este navegador no las tiene. Chrome en esta máquina no expone el contador de GPU disjunto (disjoint timer), así que el tiempo de GPU por frame está ausente y los registros imprimen 0. WebGL2 no proporciona el contador de muestras de oclusión. La cifra de CPU del proceso que imprime la página es 100 por ciento en cada lenguaje, porque el reloj de Emscripten sigue a la pestaña y el bucle nunca duerme. No es comparable con el 126 a 127 por ciento nativo de un núcleo de la Tabla 5. El uso y la potencia de GPU de abajo vienen de muestras de nvidia-smi tomadas mientras la GPU estaba en el 15 por ciento o por encima, lo que descarta las muestras del arranque de Chrome y la muestra de después de cerrar la ventana.

**Figura 3.** El juego WASM en Chrome, después de que los cubos estaban en pantalla. Módulo de C++, WebGL2, RTX 5080 por hardware a través de ANGLE. Las líneas bajo la cuadrícula son el propio registro de la página en ese momento.

![Figura 3. El juego WASM en Chrome.](figures/figure-3-wasm.png)

**Tabla 8.** Primera pasada WASM, 10:54. Goose lidera por cerca de un 1.2 por ciento sobre Rust y por cerca de un 3 por ciento sobre C++.

| Lenguaje | FPS | Frames | Actualización de CPU ms | Frame de CPU ms | Uso de GPU | Potencia de GPU | Píxel central |
|---|---:|---:|---:|---:|---:|---:|---|
| C++ | 93.40 | 934 | 10.690 | 10.706 | 23.2% | 49.8 W | 162, 71, 28 |
| Rust | 95.32 | 954 | 10.477 | 10.491 | 23.4% | 50.4 W | 161, 71, 28 |
| Goose | **96.46** | 965 | 10.353 | 10.367 | 23.3% | 49.3 W | 161, 71, 28 |

**Tabla 9.** Segunda pasada WASM, 11:03, observada en pantalla. Rust lidera. Goose y Rust han intercambiado lugares dentro de una banda de cerca del dos por ciento. C++ se mantiene en 93.3 fps.

| Lenguaje | FPS | Frames | Actualización de CPU ms | Frame de CPU ms | Uso de GPU | Potencia de GPU | Píxel central |
|---|---:|---:|---:|---:|---:|---:|---|
| C++ | 93.29 | 933 | 10.703 | 10.719 | 22.7% | 49.8 W | 160, 70, 27 |
| Rust | **95.26** | 953 | 10.482 | 10.497 | 24.0% | 49.3 W | 161, 71, 27 |
| Goose | 94.36 | 944 | 10.581 | 10.598 | 23.7% | 49.2 W | 160, 70, 27 |

Una frame tarda de 10.4 a 10.7 ms, y ese es el mismo tiempo que se pasa en la CPU. En esta PC, la tarjeta gráfica termina de dibujar mientras el programa todavía escribe las matrices de los cubos, así que la tarjeta no es la parte lenta. La tarjeta gráfica estuvo cerca del 23 por ciento de ocupación, y consumió cerca de 50 W para los tres, frente a cerca de 2.29 ms, del 60 al 64 por ciento y cerca de 76 W en la ejecución nativa de la Tabla 5. Escribir las matrices aquí es cerca de 2.2 a 2.4 veces más lento que ese mismo trabajo en el juego nativo. El cambio de rango respecto de la ejecución nativa es el cambio de compilador: un clang, el mismo ancho de SIMD, y la ruta AVX2 de MSVC ya no está. Una ventaja de un por ciento que se invierte cuando se repite la prueba es un empate para este FPS (cuadros por segundo) en esta PC. Las filas de teléfono de la Tabla 14 son un resultado aparte.

La Tabla 10 es la otra mitad de esa prueba de rendimiento del navegador: la descarga comprimida, y el tiempo desde que la página empieza a cargar hasta la primera frame. Los módulos son los archivos puntuados. No se volvieron a compilar para este reloj, y no se reescribieron los registros de las 10:54 y de las 11:03. Cada uno de los tres arranques usó un perfil nuevo de Chrome, así que la compilación fue en frío, en la cuadrícula de 64 al cubo. El reloj es el origen de tiempo de la página, leído en el primer dibujo de los cubos y en el flush que los presenta. La transferencia por localhost, de entre 4 y 18 ms, se resta, así que la columna medida de la primera frame tiene un tiempo de descarga de cero. Esa columna es la compilación, la preparación de WebGL y la primera escritura de las matrices en este PC. Las medianas son 428.5 ms, 407.3 ms y 464.3 ms. Rust llega un poco antes a la frame local. Los tres arranques de un mismo lenguaje se mueven más que la brecha entre C++ y Rust.

La descarga del teléfono está calculada, porque se quitó esa transferencia por localhost. La tasa es el perfil 4G de WebPageTest, 9 Mbit/s de bajada, el mismo enlace descendente nominal que Chrome DevTools llama Fast 4G. El tiempo de transferencia usa Brotli, la compresión que un navegador solicita antes que gzip. Brotli cambia el tamaño de la descarga y no cambia el FPS (cuadros por segundo) una vez compilado el módulo. La descarga Brotli es el módulo de WebAssembly más el archivo JavaScript, por ocho, dividido entre 9,000,000 y luego redondeado al milisegundo más cercano. El mismo perfil también nombra un viaje de ida y vuelta de 170 ms. Esa espera dura lo mismo para los tres, así que no entra en la suma. Las sumas son 454.5 ms para C++, 475.3 ms para Rust y 511.3 ms para Goose. C++ lidera esa suma por 20.8 ms. Los tres arranques en frío de cada lenguaje ya abarcan más que eso, así que un inicio puede caer del otro lado. El orden de tamaño de los archivos no se mueve.

**Tabla 10.** Tamaño WASM comprimido, descarga 4G calculada y tiempo hasta la primera frame. La descarga es el módulo de WebAssembly más el archivo JavaScript que lo carga. Se quitó la descarga medida, así que la fila de 4G reemplaza un cero. El valor más bajo de cada fila está marcado. El FPS (cuadros por segundo) sigue en las Tablas 8 y 9.

| | C++ | Rust | Goose |
|---|---:|---:|---:|
| Archivos gzip, bytes | **32,942** | 87,289 | 57,881 |
| Archivos Brotli, bytes | **29,480** | 76,580 | 52,317 |
| Descarga 4G, 9 Mbit/s, ms | **26** | 68 | 47 |
| Primera frame, arranque 1, ms | 430.6 | **423.4** | 464.3 |
| Primera frame, arranque 2, ms | **368.0** | 407.3 | 456.7 |
| Primera frame, arranque 3, ms | 428.5 | **380.1** | 527.5 |
| Mediana de la primera frame, ms | 428.5 | **407.3** | 464.3 |
| Mediana más 4G, ms | **454.5** | 475.3 | 511.3 |

## 5. Tamaños de los datos

Hay dos tamaños de datos que explicar. Uno es cuánta RAM usa la base de datos mientras corre. El otro es el tamaño de los archivos que se distribuyen: la descarga del navegador, y el programa del juego nativo en el disco. La memoria pico, en la sección 2, es cuánta RAM ocupa la base de datos mientras trabaja. En la pasada observada ese pico de RAM es 247.5 MB para Goose, 600.1 MB para C++ y 694.1 MB para Rust. Los tamaños de esta sección son lo que un navegador descarga antes de que corra el juego WASM, y cuánto pesa el ejecutable del juego nativo una vez que los tres comparten el runtime de Visual C. Las Tablas 4 y 7 son relojes de arranque en este PC, sin descarga añadida. En un juego de navegador el jugador siente esa descarga comprimida de manera directa, como parte de la espera antes de la primera frame de la Tabla 10. Los navegadores piden primero Brotli y, si no, recurren a gzip. La Tabla 11 son los archivos de juego ya compilados, comprimidos como los distribuye un host estático: gzip en el nivel 9 y Brotli en la calidad 11. El jugador espera juntos el módulo de WebAssembly y el archivo JavaScript que lo carga. La compresión no cambia el FPS (cuadros por segundo) después de que el módulo se ha compilado. Los archivos de la Tabla 6 son un enlace distinto, de 171,008, 290,304 y 236,032 bytes, porque el runtime de C está dentro del ejecutable. No son esta tabla.

**Tabla 11.** Bytes en disco para el juego. La columna del ejecutable es el programa de cubos para PC que carga el runtime compartido de Visual C, no la base de datos, no el enlace estático de Goose y no los archivos de la Tabla 6. Están marcados el ejecutable de juego más pequeño y la descarga Brotli más pequeña. Todas las cifras son tamaños de archivo medidos.

| Lenguaje | Ejecutable del juego | Módulo WASM | Archivo JS | WASM + JS en crudo | gzip | Brotli |
|---|---:|---:|---:|---:|---:|---:|
| C++ | **27,136** | 46,990 | 30,021 | 77,011 | 32,942 | **29,480** |
| Rust | 139,776 | 130,783 | 74,339 | 205,122 | 87,289 | 76,580 |
| Goose | 57,344 | 67,977 | 75,796 | 143,773 | 57,881 | 52,317 |

Normalmente, WebAssembly se comprime a cerca del 44 al 48 por ciento de su tamaño en crudo. El archivo JavaScript que carga ese módulo es texto repetitivo, así que se comprime más, a cerca del 26 al 28 por ciento de su tamaño en crudo. C++ es el archivo de juego más pequeño que ve un jugador o un instalador: 27,136 bytes en nativo, y 29,480 bytes para la descarga Brotli. El juego de Goose que carga ese runtime compartido tiene 57,344 bytes. El módulo de WebAssembly de Goose es más pequeño que el de Rust, 67,977 bytes frente a 130,783, porque el módulo de Rust lleva más de su biblioteca estándar. En conjunto, la descarga Brotli de Goose es de 52,317 bytes y la de Rust es de 76,580. La descarga de C++ es el 56 por ciento de la descarga de Goose y el 38 por ciento de la descarga de Rust.

**Tabla 12.** La transferencia 4G, mostrada como aritmética. Los bytes por ocho, divididos entre 9,000,000 bit/s. WebPageTest etiqueta ese enlace descendente como 4G. Redondeado al milisegundo más cercano. Esto no fue una descarga cronometrada. La fila redondeada es la fila 4G de la Tabla 10.

| | C++ | Rust | Goose |
|---|---:|---:|---:|
| Archivos Brotli, bytes | 29,480 | 76,580 | 52,317 |
| Por ocho, bits | 235,840 | 612,640 | 418,536 |
| A 9,000,000 bit/s, ms | 26.2 | 68.1 | 46.5 |
| Redondeado a 1 ms | **26** | 68 | 47 |

A 9 Mbit/s, la brecha entre la más pequeña y la más grande de estas tres descargas de código es de 42 ms. Eso es real, y también es pequeño al lado de un paquete de texturas, una banda sonora o una caché de shaders. Para esta prueba de cubos, el lenguaje no acorta una espera que el jugador pueda sentir cuando el arte ya es grande. Para un juguete web pequeño, sin paquete de recursos, la columna del código es la espera, y la Tabla 10 le suma encima la compilación en esta PC y la primera escritura de las matrices. Una herramienta de larga ejecución se interesa por el pico de RAM de la sección 2. Un jugador que espera para empezar una partida se interesa por las Tablas 10 y 11.

## 6. Modo juego WASM en el teléfono

El teléfono y esta PC no responden a la misma pregunta. En esta PC, WebAssembly se juzga por cuánto se espera antes de que el juego empiece. En un teléfono, se juzga por el FPS (cuadros por segundo) en la cuadrícula del estudio, que es la cuadrícula 64.

Las Tablas 8 y 9 son WebAssembly en esta PC, en la RTX 5080. Esas ejecuciones llegaron a 93 a 96 cuadros por segundo, y la tarjeta gráfica usó cerca de 50 W. Un teléfono no tiene esa tarjeta, así que esos números no son resultados de teléfono. La Tabla 10 es ese tiempo de Chrome en esta PC más una descarga 4G calculada. Los mismos tres archivos tienen el mismo tamaño en un teléfono: a 9 Mbit/s, el tiempo 4G no cambia. Ocho teléfonos ejecutaron después la misma escena, una pasada cada uno, el 18 de diciembre de 2026. La pantalla sigue siendo de 1280 por 720. La Tabla 14 tiene dos secciones. La cuadrícula 16 dura 4 segundos y dibuja 49,152 triángulos. La cuadrícula 64 dura 10 segundos, dibuja 3,145,728 triángulos, y es la cuadrícula de este estudio. La Tabla 15 es el tamaño de la descarga y el tiempo hasta la primera frame. Esos tres archivos son los mismos en cada teléfono, así que no son columnas extra de la Tabla 14.

**Figura 4.** La página del teléfono, mostrada en el LG Wing: el menú, el informe del teléfono y una ejecución mientras los cubos se dibujan.

![Figura 4. La página del teléfono en el LG Wing.](figures/figure-4-phone.png)

**Tabla 14.** Prueba de ocho teléfonos. La sección de cuadrícula 16 es de 4 segundos y 49,152 triángulos. La sección de cuadrícula 64 es de 10 segundos, 3,145,728 triángulos, y es la cuadrícula del estudio. El FPS (cuadros por segundo) más alto de cada fila está marcada, excepto la celda de Rust de la cuadrícula 16 del A55, que se imprime pero no se marca. La pantalla es de 1280 por 720. gpu_ms es 0 en cada línea. El iPhone 16e y el iPhone XR usaron Safari. El iPhone 15 usó Chrome. El iPhone 17 Pro usó Edge. Cada teléfono Android usó Chrome. Chrome informa esos teléfonos como Android 10, así que la cadena de la GPU es la identidad. El registro del LG Wing es la página anterior: registra gl_error 1280. Los otros siete rechazaron el contador de GPU (timer) y luego registraron gl_error 0.

| Teléfono | Navegador | GPU | Cuadrícula | Triángulos | C++ | Rust | Goose |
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

**Tabla 15.** Esta tabla compara el tamaño de la descarga y el tiempo hasta la primera frame para cada lenguaje. La descarga Brotli es el módulo de WebAssembly más el archivo JavaScript que lo carga. Ese es el archivo que un navegador solicita antes que gzip. La columna 4G es esa descarga a 9 Mbit/s, el mismo cálculo que la Tabla 10, no una descarga cronometrada en un teléfono. La primera frame es la mediana en este PC, de la Tabla 10. Los teléfonos no cronometraron una primera frame. El valor más bajo de cada columna está marcado.

| Lenguaje | Archivos Brotli, bytes | Descarga 4G, ms | Primera frame en este PC, ms | Primera frame más 4G, ms |
|---|---:|---:|---:|---:|
| C++ | **29,480** | **26** | 428.5 | **454.5** |
| Rust | 76,580 | 68 | **407.3** | 475.3 |
| Goose | 52,317 | 47 | 464.3 | 511.3 |

C++ tiene la descarga más pequeña: el módulo de WebAssembly y el archivo JavaScript que lo carga, comprimidos juntos. Esa descarga es también la transferencia 4G calculada más corta. Rust muestra la primera imagen antes cuando esa descarga no se cuenta. Si se añade la transferencia 4G, C++ va adelante por 20.8 ms. Un arranque en frío ya varía por más de 20.8 ms, así que otro inicio puede caer del otro lado.

En las filas de cuadrícula 64, el iPhone 17 Pro y el iPhone 16e mantienen a C++ y a Rust cerca de la tasa de WebAssembly en la PC, y Goose cae a cerca de 75 fps. Escribir las matrices se mantiene cerca de 13 a 15 ms, mientras los otros dos bajan a cerca de 9 a 11 ms. En el S26 Ultra, el S23 FE, el A55 y el Wing, la frame completa es más larga y los tres lenguajes quedan cerca entre sí. Escribir las matrices en el Wing en la cuadrícula 64 tarda cerca de 73 ms, frente a cerca de 10.5 ms de ese mismo trabajo en esta PC. Goose es el más lento de los tres en cada fila de cuadrícula 64. Una pasada anterior de cuadrícula 64 en el Wing tenía a C++ ligeramente por delante de Rust, 13.65 fps frente a 13.60, así que la ventaja de dos por ciento de ese teléfono no es estable. En la cuadrícula 16 el píxel central es 208, 92, 36, excepto la línea de C++ del Wing, que es 209, 92, 36, y el A55, que es 208, 91, 36. En el A55, la celda de Rust de la cuadrícula 16 imprime 1,246.76 cuadros por segundo, pero 8,860 frames en 4.0004 segundos no dan ese número, así que esa celda no está marcada. Su línea de cuadrícula 64 es consistente.

No se construyó y no se ejecutó una aplicación nativa de teléfono, compilada para ARM y enlazada con la API de gráficos propia del teléfono. La Tabla 14 es el FPS (cuadros por segundo) del teléfono. La Tabla 15 es la descarga y la primera frame en esta PC. Las filas de FPS (cuadros por segundo) no reemplazan esa descarga. Las Tablas 4 y 7 son arranques de Windows. La Tabla 6 es la pasada de Windows en la que cada lenguaje escribe su propio seno.

## 7. Ganador por producto

Hay un lenguaje de programación ganador para cada uso. Para una base de datos, la pregunta es si cabe en la memoria. Para un juego 3D para PC, la pregunta es si la cadencia se mantiene estable. Para una página web en esta PC, la pregunta es si arranca antes de que el jugador se vaya. Para la misma página en un teléfono, la pregunta es si la cadencia se mantiene estable.

**Tabla 13.** Un ganador por producto. Las filas en la PC se midieron en este equipo. La fila del teléfono es la sección 6. No es una afirmación de que los otros dos no puedan distribuirse. La fila nativa es la Tabla 5.

| Producto que se usa | Lo que ese mercado necesita | Lo que se midió | Ganador |
|---|---|---|---|
| Aplicación de un solo hilo. Herramientas, compiladores, canalizaciones de contenido y servicios cuyo tiempo son datos de tamaño variable en un núcleo. | Caudal de trabajo y RAM. Alguien ejecuta el programa durante minutos u horas. Menos memoria y una ejecución más corta ahorran tiempo. | Base de datos observada: Goose 509.881 ms y 247.5 MB, Rust 967.750 ms y 694.1 MB, C++ 1,033.687 ms y 600.1 MB. La misma suma de verificación. La pasada de las 11:36 quedó ordenada del mismo modo. El tiempo hasta main, Tabla 4, es de cerca de 10 a 13 ms y no cierra esa brecha. | <img src="figures/win-goose.png" alt="Goose" width="88"> |
| Juego 3D nativo. Un título para PC o para consola con su propia ventana, un hilo de renderizado y una canalización de recursos. Los hilos y un callback del sistema operativo forman parte del producto. | Un tiempo de frame sostenido, un controlador y un motor para los que la industria ya tiene personal, y un binario que se pierde en el ruido al lado de los recursos. | Los tres cargan el runtime compartido de Visual C. C++ ejecuta la frame a 219.3 fps frente a 211.6 de Goose y 209.1 de Rust. La GPU empata en 2.29 ms. Los ejecutables son de 27 KB, 57 KB y 140 KB. El archivo estático de Goose, de 240 KB, no es esta puntuación. La Tabla 6, donde el seno está escrito en el programa, es una pregunta distinta y no es este premio. | <img src="figures/win-cpp.png" alt="C++" width="88"> |
| Juego WASM en la PC. El mismo programa en Chrome en este PC. El código llega como WebAssembly, y la espera antes de jugar forma parte del producto. | Tiempo hasta la primera frame en este PC. El arte domina la descarga de un juego real. Un lenguaje sigue ganando en el tamaño del código. | En esta PC el FPS (cuadros por segundo) es un empate: cerca de 93 fps para C++ y de 94 a 96 fps para Rust y Goose. Descarga Brotli de 29.5 KB para C++, 76.6 KB para Rust y 52.3 KB para Goose. Tiempo mediano hasta la primera frame en este PC, con la transferencia por localhost eliminada: 428.5 ms, 407.3 ms, 464.3 ms. Más una transferencia 4G calculada a 9 Mbit/s: 454.5 ms, 475.3 ms, 511.3 ms. La ventaja de 20.8 ms queda dentro de la dispersión de los arranques en frío. La Tabla 15 es esta fila. | <img src="figures/win-cpp.png" alt="C++" width="88"> |
| Juego WASM de teléfono. La misma escena en un navegador de teléfono. | Un FPS (cuadros por segundo) sostenido en la cuadrícula del estudio. Los módulos son los archivos de la PC. Esta fila no cronometra una descarga en el teléfono ni una primera frame en el teléfono. | Tabla 14, cuadrícula 64, una pasada, 3,145,728 triángulos. Rust lidera en siete teléfonos. En el iPhone 17 Pro y en el iPhone 16e, Rust está en 106.77 y 96.07 fps y Goose cae a cerca de 75. En el Galaxy S23 FE, C++ está en 31.42 y Rust en 30.82. En los teléfonos más lentos los tres se mantienen cerca. Goose queda último en cada fila de cuadrícula 64. La cuadrícula 16 es una comprobación más corta y no es este premio. Ningún teléfono devolvió un tiempo de GPU. | <img src="figures/win-rust.png" alt="Rust" width="88"> |

Goose es el ganador para una aplicación nueva de un solo hilo cuyo tiempo se va en registros de tamaño variable y en diccionarios, que es lo que es esta base de datos. En la pasada observada terminó en 510 ms y 247.5 MB. Rust tardó 968 ms y 694 MB. C++ tardó 1,034 ms y 600 MB. La pasada anterior quedó ordenada del mismo modo. El margen es lo bastante amplio como para que el movimiento entre las dos pasadas no cambie el premio. El programa de C++ ya reserva su almacenamiento y guarda los nombres cortos dentro del objeto string, así que esta brecha es frente a esa biblioteca, en este único programa. Un host de plugins, un grupo de hilos o un procedimiento de ventana queda fuera del premio. Goose no tiene punteros a función ni memoria compartida. Rust y C++ cubren ese mercado. Rust es el que más se acerca de los dos cuando esta base de datos es la carga de trabajo y la seguridad de la memoria es un requisito. C++ es el que más se acerca cuando el programa tiene que absorber una base de código C++ existente. La Tabla 4 es el tiempo hasta main, cerca de 10 a 13 ms en un arranque en caliente. Eso no cambia el premio. Rust sigue siendo el binario de aplicación más pequeño, en la Tabla 2.

C++ es el ganador para un juego nativo que llama a la biblioteca matemática de la plataforma. En la pasada en la que los tres cargan VCRUNTIME140.dll, ganó la frame que este estudio usa para el premio, y produjo el ejecutable de juego más pequeño. El margen de C++ a Rust es de cerca del cinco por ciento, lo que no va a decidir por sí solo un juego divertido. Goose queda entre los dos, a 211.6 fps y 57 KB. Rust es la alternativa cuando el equipo quiere seguridad de la memoria y acepta una escritura de las matrices un poco más lenta y un binario de 140 KB. Un título 3D distribuido todavía incluye la ventana, los hilos y el controlador gráfico. En este estudio la ventana y los hilos están escritos en C, y la frame cronometrada favorece a C++. El resultado de la base de datos no mueve este premio, porque una frame no es una base de datos. El tiempo de la mañana hasta la primera imagen queda cerca entre los tres lenguajes, con medianas en caliente de 144.6 ms, 155.4 ms y 148.9 ms. El archivo de Goose de ese arranque era el runtime estático.

La Tabla 6 responde una pregunta distinta, y no mueve el premio de arriba. Con el seno escrito en el programa, y sin importación de VCRUNTIME140.dll, Rust ejecuta la frame a 336.54 fps, C++ a 250.23 y Goose a 86.65. Rust terminó de escribir las matrices más rápido de lo que la tarjeta gráfica terminó de dibujar. C++ sigue siendo el más pequeño de esos tres archivos, con 171,008 bytes frente a 236,032 y 290,304. Un equipo que distribuye con la biblioteca matemática de la plataforma debería partir de la Tabla 5. Un equipo que quería que la comparación fuera la aritmética propia del lenguaje, y no una llamada a la biblioteca de C compartida, debería leer la Tabla 6. En esa lectura Rust lidera la frame, y Goose debería conservar la llamada a la biblioteca, porque la Tabla 5 es el Goose más rápido.

C++ es el ganador para un juego WASM para PC, según el criterio medido en este PC: la espera antes de jugar. En esta PC el FPS (cuadros por segundo) no separa a los lenguajes una vez que comparten un compilador y un ancho de SIMD. Rust alcanza un poco antes la primera frame local. Se quitó la descarga medida, así que la espera del teléfono añade una transferencia 4G a 9 Mbit/s. Esa suma es 454.5 ms para C++, 475.3 ms para Rust y 511.3 ms para Goose. C++ lidera por 20.8 ms, que queda dentro de la dispersión de los tres arranques en frío. La Tabla 15 es ese tamaño, ese tiempo de 4G y la primera frame de este PC. El FPS (cuadros por segundo) del teléfono no reemplaza esa suma. La base de datos de la sección 2 no se ha medido bajo WebAssembly, y este premio no cubre un juego web cuyo tiempo de CPU sea ese tipo de trabajo. Los recursos de un juego real deberían comprimirse con Brotli de todos modos. Ellos, y no estos módulos, fijarán la espera cuando el arte sea grande. Para un juego web pequeño en este PC, un lenguaje sigue ganando en el tamaño del código, y ese lenguaje es C++.

Rust es el ganador para el juego WASM de teléfono en la cuadrícula del estudio. La sección de cuadrícula 64 de la Tabla 14 es esa medición. Rust lidera en siete de los ocho teléfonos. La brecha es grande en el iPhone 17 Pro y en el iPhone 16e, donde Goose cae a cerca de 75 fps. En el Galaxy S23 FE, C++ lidera por un margen pequeño, 31.42 fps frente a 30.82, y en los teléfonos más lentos los tres se mantienen cerca. Goose queda último en cada fila de cuadrícula 64. La cuadrícula 16 es una carga de trabajo distinta y no es este premio. Ningún teléfono devolvió un tiempo de GPU, y ningún teléfono cronometró una primera frame. La descarga de la Tabla 15 son los archivos de la PC, así que no elige al ganador del teléfono. Decoy3D es mi aplicación de Windows, y puede exportar un juego WASM. Esta fila de teléfono encaja con probar Rust para ese juego exportado. La Tabla 6 es una pasada de matemática propia de Windows y no se transfiere a WebAssembly. La Tabla 5 sigue favoreciendo a C++ en la frame nativa de runtime igual, por cerca del cinco por ciento, y Decoy3D es una base de código C++ existente, así que estos resultados no dan una razón suficiente para modificar el motor 3D a otro lenguaje.

Goose es un lenguaje nuevo. Estas puntuaciones son Goose v2026.6, medidas el 18 de diciembre de 2026. Podría ejecutar otra serie de estas pruebas en el futuro y comparar cómo evoluciona el rendimiento.

## 8. Fuentes y cómo repetir las mediciones (Apéndice)

La línea de autores citada arriba es la publicada con el repositorio de Goose. Goose aquí es v2026.6, runtime 7dae532b125a. El compilador de C++ de la base de datos es 19.42.34436. rustc es 1.100.0. Las fuentes son un repositorio. Las rutas de abajo son directorios dentro de él.

Base de datos: `app/cpp`, `app/rust` y `app/goose`. El ejecutable toma el número de órdenes. Ningún argumento significa 200,000 órdenes, una comprobación breve, y esa ejecución no coincidirá con las tablas. Las dos pasadas de la sección 2 se iniciaron con 2,000,000, dos calentamientos y luego tres ejecuciones medidas, C++ luego Rust luego Goose, con cuatro segundos entre lenguajes. La ventana de consola observada es la pasada de las 11:40. La pasada de las 11:36 usó el mismo protocolo. La Figura 1 es una ejecución única posterior de los mismos tres programas, conservada como captura de la prueba.

Juego nativo: `game/cpp`, `game/rust` y `game/goose`. El ejecutable toma una cuadrícula opcional y una duración de medición en segundos. Ningún argumento significa 64 cubos por lado, 262,144 cubos, durante 10 segundos. La Figura 2 es la ventana de C++ mientras esa cuadrícula está en pantalla. La Tabla 5 es la pasada de la tarde, cuadrícula 64 y 10 segundos, C++ luego Rust luego Goose. C++ y Rust son los ejecutables de release, de 27,136 y 139,776 bytes, y ambos importan VCRUNTIME140.dll. Goose, en esa pasada, fue el main.c generado, goose_runtime.c y platform.c, compilados con `cl /O2 /MD`. platform.c también recibió `/Oi /Ot /arch:AVX2`. El enlace fue opengl32, user32 y gdi32, y el archivo tiene 57,344 bytes e importa VCRUNTIME140.dll. El archivo estático de Goose de la mañana se quedó en la máquina de medición y no está en este repositorio. Ese archivo tenía 240,128 bytes. La Tabla 7 usó una compilación posterior de la mañana que imprimió una vez después del primer SwapBuffers, lanzada como cuadrícula 64 y 1 segundo de medición. Esa impresión se quitó después, y se restauró el ejecutable estático puntuado.

La Tabla 6 es una pasada posterior de la misma tarde. El seno y el coseno son el polinomio de Cephes de la sección 3, detrás de `/DOWN_MATH` en el archivo de C++, la característica de Cargo `ownmath` en el archivo de Rust, y `main_ownmath.goose`. C++ fue `cl /MT /O2 /Oi /Ot /GL /arch:AVX2 /fp:precise /std:c++20` con optimización en tiempo de enlace, escrito al lado del árbol de compilación, de modo que `build/Release/cube_bench.exe` se mantuvo en 27,136 bytes. Rust usó `RUSTFLAGS` `target-cpu=native` y `target-feature=+crt-static`, con el directorio target puesto fuera del repositorio, de modo que `target/release/cube_bench.exe` se mantuvo en 139,776 bytes. Goose fue `goose build -o` de `main_ownmath.goose`, de modo que `cube_bench.exe` se mantuvo en 240,128 bytes. Los tres archivos de la Tabla 6 no importan VCRUNTIME140.dll. El orden fue C++ luego Rust luego Goose, cuadrícula 64, 10 segundos, cuatro segundos entre lenguajes. El barrido de error fue un programa de C aparte, `/O2 /fp:precise`, con paso de 0.0001 desde -40 hasta 40, contra sinf y cosf.

WASM: `wasm`. `build.bat` escribe los tres módulos. `node run.js cpp rust goose`, con `GRID` y `SEC` establecidos, abre un perfil nuevo de Chrome por lenguaje y escribe `build/cpp.log`, `build/rust.log` y `build/goose.log`. La sección 4 es la pasada de las 10:54 y la pasada observada de las 11:03. Los tamaños comprimidos son gzip de nivel 9 y Brotli de calidad 11 de esos archivos. La Figura 3 es la página de Chrome después de que los cubos se estaban dibujando, y la línea del renderizador en la captura nombra a la RTX 5080. La Tabla 10 sirvió esos mismos módulos desde 127.0.0.1 en un puerto privado, con el reloj de la primera frame en la página, y escribió su registro fuera del directorio de compilación. Los tres registros oficiales siguen siendo la pasada de las 11:03. La columna 4G es la descarga Brotli por ocho, dividido entre 9,000,000. No fue una descarga cronometrada. La Tabla 14 es `wasm/Some phone test results`, una pasada de cuadrícula 16 y una pasada de cuadrícula 64 de cada botón. El archivo del LG Wing es la página anterior. Los otros siete rechazaron el contador de GPU (timer) y luego registraron gl_error 0. La Figura 4 es esa página. La Tabla 15 repite el par Brotli de la Tabla 10, el tiempo 4G calculado y la mediana de la primera frame en esta PC.

Las celdas sombreadas son el mejor valor de esa fila o, en las tablas de juego, el mejor valor que nombra la leyenda. Dos pasadas de la aplicación, una ejecución del juego 3D para PC con el runtime compartido de Visual C, una ejecución de juego nativo con matemática propia y dos ejecuciones de WASM en la PC muestran la clasificación en la PC. La categoría de teléfono es una pasada en ocho teléfonos. No son un estudio de varianza de varios días. Las tablas de arranque añaden tres inicios cada una. Las cuatro figuras ilustran las pruebas. Las puntuaciones se quedan en las tablas.
