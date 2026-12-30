cmake_minimum_required(VERSION 3.25)
project(Killzone-2-running-natively-on-Windows CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_EXTENSIONS OFF)

# clang-cl is required for guaranteed tail calls ([[clang::musttail]]) in generated PPU code.
if(NOT CMAKE_CXX_COMPILER_ID STREQUAL "Clang")
  message(FATAL_ERROR "clang-cl / clang is required (guaranteed tail calls)")
endif()

# AVX1 + FMA3 baseline ONLY. Never enable AVX2 or 256-bit intrinsics.
# FMA3 (_mm_fmadd_*) is allowed; all 256-bit work is written as 128-bit AVX1/SSE or scalar.
set(KZ_ISA_FLAGS -mavx -mfma -fno-strict-aliasing)
add_compile_options(${KZ_ISA_FLAGS})
if(MSVC)
  add_compile_options(/clang:-ffp-contract=off)
else()
  add_compile_options(-ffp-contract=off)
endif()

# Enforce the ISA policy: AVX2 and v3 baseline flags are hard errors.
foreach(flag IN LISTS CMAKE_CXX_FLAGS CMAKE_CXX_FLAGS_RELEASE CMAKE_CXX_FLAGS_DEBUG)
  if(flag MATCHES "avx2|x86-64-v3|AVX2")
    message(FATAL_ERROR "AVX2 flag forbidden by ISA policy: ${flag}")
  endif()
endforeach()

find_package(Python3 COMPONENTS Interpreter QUIET)
if(Python3_Interpreter_FOUND)
  add_custom_target(check_no_avx2 ALL
    COMMAND ${Python3_EXECUTABLE} ${CMAKE_SOURCE_DIR}/tools/check_no_avx2.py ${CMAKE_SOURCE_DIR}
    COMMENT "Auditing sources for AVX2 / 256-bit intrinsics"
    VERBATIM)
endif()

add_executable(ppurecomp
  tools/ppurecomp/main.cpp
  tools/ppurecomp/emit.cpp)
target_include_directories(ppurecomp PRIVATE runtime/include tools/ppurecomp)

add_library(kz_runtime STATIC
  runtime/src/memory.cpp
  runtime/src/game_link.cpp
  runtime/src/elf.cpp
  runtime/src/syscalls.cpp)
target_include_directories(kz_runtime PUBLIC runtime/include)
target_compile_options(kz_runtime PRIVATE -O2 -W3 -D_CRT_SECURE_NO_WARNINGS)

add_library(kz_gpu_stub STATIC gpu/src/vk_stub.cpp)
target_include_directories(kz_gpu_stub PUBLIC gpu/include runtime/include)
target_compile_options(kz_gpu_stub PRIVATE -O2 -W3 -D_CRT_SECURE_NO_WARNINGS)

add_executable(killzone-2-running-natively-on-windows runtime/src/main.cpp)
target_link_libraries(killzone-2-running-natively-on-windows PRIVATE kz_runtime kz_gpu_stub)
target_compile_options(killzone-2-running-natively-on-windows PRIVATE -O2 -W3 -D_CRT_SECURE_NO_WARNINGS)

# SPU recompiler and its ISA table live in Python; no compiled tool yet.
if(Python3_Interpreter_FOUND)
  add_custom_target(spurecomp
    COMMAND ${Python3_EXECUTABLE} ${CMAKE_SOURCE_DIR}/tools/spurecomp/spurecomp.py --help
    COMMENT "SPU recompiler (Python) available"
    VERBATIM)
endif()
