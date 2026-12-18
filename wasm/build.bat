@echo off
setlocal
set EMSDK_QUIET=1
if not defined EMSDK if exist "%USERPROFILE%\tools\emsdk\emsdk_env.bat" set EMSDK=%USERPROFILE%\tools\emsdk
if not defined EMSDK (
  echo Set EMSDK to the emsdk directory.
  exit /b 1
)
call "%EMSDK%\emsdk_env.bat"
cd /d "%~dp0"
if not exist build mkdir build

set FLAGS=-O3 -msimd128 -flto -sMIN_WEBGL_VERSION=2 -sMAX_WEBGL_VERSION=2 -sALLOW_MEMORY_GROWTH=1 -sINITIAL_MEMORY=67108864 -sMAXIMUM_MEMORY=1073741824 -sSTACK_SIZE=1048576 -sEXIT_RUNTIME=1 -sASSERTIONS=0 -sENVIRONMENT=web

echo === cpp ===
emcc cpp_main.cpp platform_wasm.c %FLAGS% -o build\cpp.js
if errorlevel 1 exit /b 1

echo === rust ===
emcc -O3 -msimd128 -c platform_wasm.c -o build\platform_wasm.o
if errorlevel 1 exit /b 1
rustc --edition 2021 --target wasm32-unknown-emscripten -C opt-level=3 -C codegen-units=1 -C panic=abort -C target-feature=+simd128 -C linker=%EMSDK%\upstream\emscripten\emcc.exe -C link-arg=build\platform_wasm.o -C link-arg=-O3 -C link-arg=-msimd128 -C link-arg=-sMIN_WEBGL_VERSION=2 -C link-arg=-sMAX_WEBGL_VERSION=2 -C link-arg=-sALLOW_MEMORY_GROWTH=1 -C link-arg=-sINITIAL_MEMORY=67108864 -C link-arg=-sMAXIMUM_MEMORY=1073741824 -C link-arg=-sSTACK_SIZE=1048576 -C link-arg=-sEXIT_RUNTIME=1 -C link-arg=-sASSERTIONS=0 -C link-arg=-sENVIRONMENT=web -o build\rust.js rust_main.rs
if errorlevel 1 exit /b 1

if not defined GOOSE if exist "%USERPROFILE%\tools\goose-v2026.6\goose-v2026.6-windows-x64\goose.exe" set GOOSE=%USERPROFILE%\tools\goose-v2026.6\goose-v2026.6-windows-x64\goose.exe
if not defined GOOSE (
  echo Set GOOSE to goose.exe.
  exit /b 1
)
set GOOSE_MAIN=%~dp0..\game\goose\main.goose
if not exist "%GOOSE_MAIN%" (
  echo Missing ..\game\goose\main.goose
  exit /b 1
)

echo === goose ===
"%GOOSE%" -o build\goose_prog.c -O2 --stack-reserve 128M "%GOOSE_MAIN%"
if errorlevel 1 exit /b 1
"%GOOSE%" --emit-runtime build\goose_runtime.c
if errorlevel 1 exit /b 1
emcc build\goose_prog.c build\goose_runtime.c platform_wasm.c %FLAGS% -o build\goose.js
if errorlevel 1 exit /b 1

copy /Y www\index.html build\index.html >nul
echo BUILD_OK
exit /b 0
