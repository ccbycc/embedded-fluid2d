cmake_minimum_required(VERSION 3.16)

project(embedded_fluid2d LANGUAGES CXX)

include(CTest)

option(EMBEDDED_FLUID2D_BUILD_BENCHMARKS
       "Build the dependency-free host benchmarks"
       ON)

# Enable the module smoke tests when the modules are included from this
# top-level project. They remain independently configurable in each module.
set(FLUID2D_BUILD_TESTS ${BUILD_TESTING} CACHE BOOL
    "Build fluid2d host tests" FORCE)
set(DOOM_FIRE_BUILD_TESTS ${BUILD_TESTING} CACHE BOOL
    "Build doom_fire host tests" FORCE)

add_subdirectory(fluid2d)
add_subdirectory(doom_fire)

if(EMBEDDED_FLUID2D_BUILD_BENCHMARKS)
    add_executable(embedded_fluid2d_benchmark
        benchmarks/host_benchmark.cpp
    )
    target_compile_features(embedded_fluid2d_benchmark PRIVATE cxx_std_11)
    target_link_libraries(embedded_fluid2d_benchmark
        PRIVATE fluid2d doom_fire
    )
endif()

add_executable(embedded_fluid2d_demo examples/host_demo.cpp)
target_compile_features(embedded_fluid2d_demo PRIVATE cxx_std_11)
target_link_libraries(embedded_fluid2d_demo PRIVATE fluid2d doom_fire)
