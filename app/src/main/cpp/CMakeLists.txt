cmake_minimum_required(VERSION 3.22.1)
project("bkart_native")

set(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} -O2 -Wall")

add_library(
    bkart_native
    SHARED
    jni_bridge.c
)

find_library(
    log-lib
    log
)

target_link_libraries(
    bkart_native
    ${log-lib}
)
