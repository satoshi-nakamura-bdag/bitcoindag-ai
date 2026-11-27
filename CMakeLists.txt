cmake_minimum_required(VERSION 3.16)
project(bitcoindag_ai VERSION 0.1.0 LANGUAGES C)

set(CMAKE_C_STANDARD 17)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

add_executable(bdag-node
    src/main.c
)

target_compile_options(bdag-node PRIVATE
    $<$<C_COMPILER_ID:GNU,Clang>:-Wall;-Wextra;-Wpedantic;-Wconversion;-Wshadow>
)

add_executable(bdag-simulator
    sim/simulator.c
)

target_compile_options(bdag-simulator PRIVATE
    $<$<C_COMPILER_ID:GNU,Clang>:-Wall;-Wextra;-Wpedantic;-Wconversion;-Wshadow>
)

enable_testing()
add_test(NAME node_smoke_test COMMAND bdag-node --version)
add_test(NAME consensus_simulator_test COMMAND bdag-simulator)
