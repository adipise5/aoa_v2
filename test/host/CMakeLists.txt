cmake_minimum_required(VERSION 3.10)
project(aoa_host_sim C)
set(CMAKE_C_STANDARD 11)

# collect project sources (main + components)
file(GLOB MAIN_SRC "${CMAKE_SOURCE_DIR}/../..//main/*.c")
file(GLOB_RECURSE COMP_SRC "${CMAKE_SOURCE_DIR}/../../components/*/*.c")

add_executable(aoa_host_sim
    host_entry.c
    ${MAIN_SRC}
    ${COMP_SRC}
    ../host_shims/host_freertos.c
    ../host_shims/esp_timer.c
    ../host_shims/host_uart.c
)

target_include_directories(aoa_host_sim PRIVATE
    ${CMAKE_SOURCE_DIR}/../..    # project root for aoa_types.h, data/
    ${CMAKE_SOURCE_DIR}/../../main
    ${CMAKE_SOURCE_DIR}/../../components
    ${CMAKE_SOURCE_DIR}/../host_shims
    ${CMAKE_SOURCE_DIR}/../host_shims/freertos
    ${CMAKE_SOURCE_DIR}/../host_shims/driver
)

find_package(Threads REQUIRED)
target_link_libraries(aoa_host_sim PRIVATE Threads::Threads)
