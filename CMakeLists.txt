cmake_minimum_required(VERSION 3.16)

set(CMAKE_ASC_COMPILER "/usr/local/Ascend/cann-9.2.0/bin/bisheng" CACHE FILEPATH "ASC compiler")
find_package(ASC REQUIRED)

project(gelu_bench LANGUAGES CXX ASC)

include_directories(BEFORE
    ${CMAKE_CURRENT_SOURCE_DIR}/compat
    ${ASCEND_CANN_PACKAGE_LINUX_PATH}/include
    ${ASCEND_CANN_PACKAGE_LINUX_PATH}/tikcpp/tikcfw
)

add_executable(gelu_bench gelu_kernels.asc gelu_bench.cpp)

target_link_directories(gelu_bench PRIVATE
    ${ASCEND_CANN_PACKAGE_PATH}/lib64
    ${ASCEND_CANN_PACKAGE_PATH}/tools/simulator/dav_2201/lib
)

target_link_libraries(gelu_bench PRIVATE
    ascendcl
    ascendc_runtime
    unified_dlog
    ascendalog
    profapi
    mmpa
    ascend_dump
    c_sec
    error_manager
    npu_drv
)
