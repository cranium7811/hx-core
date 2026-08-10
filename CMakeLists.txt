cmake_minimum_required(VERSION 3.24)
project(hx-core LANGUAGES CXX)

# Defaults
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Build options
option(HX_ENABLE_BENCH "Build benchmarks" ON)
option(HX_ENABLE_TESTS "Build tests" ON)

# Global compile flags
if (MSVC)
  add_compile_options(/O2 /Oi /Ot /DNOMINMAX /permissive- /Zc:preprocessor)
else()
  add_compile_options(-O3 -march=native -fno-exceptions -fno-rtti -fvisibility=hidden)
endif()

# Library (header-only for now)
add_library(hx-core INTERFACE)
target_include_directories(hx-core INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/include)
# Users can opt-in to AVX etc. later

# Tests
if (HX_ENABLE_TESTS)
  add_executable(test_spsc tests/test_spsc.cpp)
  target_link_libraries(test_spsc PRIVATE hx-core)

  add_executable(test_object_pool tests/test_object_pool.cpp)
  target_link_libraries(test_object_pool PRIVATE hx-core)
endif()

# Benchmarks
if (HX_ENABLE_BENCH)
  add_executable(bench_spsc bench/bench_spsc.cpp)
  target_link_libraries(bench_spsc PRIVATE hx-core)

  add_executable(bench_pool bench/bench_pool.cpp)
  target_link_libraries(bench_pool PRIVATE hx-core)
endif()