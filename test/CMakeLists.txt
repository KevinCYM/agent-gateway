# 主机侧单元测试（不依赖 ESP-IDF）
#   cmake -S test -B build_host_test_cmake && cmake --build build_host_test_cmake
#   ./build_host_test_cmake/run_tests
# 说明：CI 里若没有 cmake，直接用 test/run_tests.sh
cmake_minimum_required(VERSION 3.16)
project(evecca_gateway_host_test C)

set(CMAKE_C_STANDARD 99)
set(CMAKE_C_STANDARD_REQUIRED ON)

set(GW_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/..")

file(GLOB PROTO_SRC   "${GW_ROOT}/components/proto/src/*.c")
file(GLOB SERVICE_SRC "${GW_ROOT}/components/service/src/*.c")
file(GLOB CONFIG_SRC  "${GW_ROOT}/components/service/config/*.c")
file(GLOB TEST_SRC    "${CMAKE_CURRENT_SOURCE_DIR}/*.c")

add_executable(run_tests ${PROTO_SRC} ${SERVICE_SRC} ${CONFIG_SRC} ${TEST_SRC})

target_include_directories(run_tests PRIVATE
    "${GW_ROOT}/components/proto/include"
    "${GW_ROOT}/components/service/include"
    "${GW_ROOT}/components/bsp/include"
    "${CMAKE_CURRENT_SOURCE_DIR}"
)

target_compile_options(run_tests PRIVATE
    -Wall -Wextra -Werror -Wshadow -Wpointer-arith -Wcast-qual -Wstrict-prototypes
)

enable_testing()
add_test(NAME host_unit_tests COMMAND run_tests)
