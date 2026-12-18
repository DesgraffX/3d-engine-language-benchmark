cmake_minimum_required(VERSION 3.24)
project(cube_bench LANGUAGES CXX)

add_executable(cube_bench src/main.cpp)
target_compile_features(cube_bench PRIVATE cxx_std_20)

if(MSVC)
  target_compile_options(cube_bench PRIVATE
    $<$<CONFIG:Release>:/O2 /Oi /Ot /GL /arch:AVX2 /DNDEBUG>)
  target_link_options(cube_bench PRIVATE
    $<$<CONFIG:Release>:/LTCG /OPT:REF /OPT:ICF>)
endif()

target_link_libraries(cube_bench PRIVATE opengl32 user32 gdi32)
