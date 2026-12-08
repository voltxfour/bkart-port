cmake_minimum_required(VERSION 3.22.1)
project(ps2_r5900_runtime C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)

get_filename_component(REPO_ROOT "${CMAKE_CURRENT_LIST_DIR}/../../../.." ABSOLUTE)
set(RUNTIME_DIR "${REPO_ROOT}/runtime")

add_library(ps2_r5900 SHARED
    "${CMAKE_CURRENT_LIST_DIR}/jni_bridge.c"
    "${RUNTIME_DIR}/src/r5900_state.c"
    "${RUNTIME_DIR}/src/ee_memory.c"
    "${RUNTIME_DIR}/src/syscall_shim.c"
    "${RUNTIME_DIR}/src/recompiled_blocks.c"
    "${RUNTIME_DIR}/src/cdvd_io.c"
    "${RUNTIME_DIR}/src/elf_loader.c"
    "${RUNTIME_DIR}/src/recomp_exec.c"
    "${RUNTIME_DIR}/src/iop_rpc.c"
    "${RUNTIME_DIR}/src/gs_fb.c"
    "${RUNTIME_DIR}/src/gs_pipeline.c"
    "${RUNTIME_DIR}/src/spu2_sync.c"
)

target_include_directories(ps2_r5900 PRIVATE
    "${RUNTIME_DIR}/include"
)

target_compile_options(ps2_r5900 PRIVATE
    -O2
    -Wall
    -Wextra
)

find_library(log-lib log)
find_library(z-lib z)
target_link_libraries(ps2_r5900 ${log-lib} ${z-lib})
