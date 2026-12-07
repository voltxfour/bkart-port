cmake_minimum_required(VERSION 3.22.1)
project(ps2_r5900_runtime C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)

set(RUNTIME_DIR ${CMAKE_CURRENT_SOURCE_DIR}/../../../runtime)

add_library(ps2_r5900 SHARED
    ${CMAKE_CURRENT_SOURCE_DIR}/jni_bridge.c
    ${RUNTIME_DIR}/src/r5900_state.c
    ${RUNTIME_DIR}/src/ee_memory.c
    ${RUNTIME_DIR}/src/syscall_shim.c
    ${RUNTIME_DIR}/src/recompiled_blocks.c
)

target_include_directories(ps2_r5900 PRIVATE
    ${RUNTIME_DIR}/include
)

target_compile_options(ps2_r5900 PRIVATE
    -O2
    -Wall
    -Wextra
)

find_library(log-lib log)
target_link_libraries(ps2_r5900 ${log-lib})
