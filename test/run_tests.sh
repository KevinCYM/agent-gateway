#!/usr/bin/env bash
# 主机侧单元测试执行脚本。
# 不依赖 ESP-IDF，也不需要 cmake：自动挑选可用编译器直接编一个可执行文件。
#
# 用法：
#   ./test/run_tests.sh              # 自动探测编译器
#   CC=clang ./test/run_tests.sh
#   ZIGCC=/path/to/zig ./test/run_tests.sh
set -euo pipefail

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
BUILD_DIR="${ROOT_DIR}/build_host_test"
BIN="${BUILD_DIR}/run_tests"

WARN_FLAGS=(-std=c99 -Wall -Wextra -Werror -Wshadow -Wpointer-arith -Wcast-qual -Wstrict-prototypes)
INC_FLAGS=(-I"${ROOT_DIR}/components/proto/include"
           -I"${ROOT_DIR}/components/service/include"
           -I"${ROOT_DIR}/components/bsp/include"
           -I"${ROOT_DIR}/test")

pick_cc() {
    if [[ -n "${CC:-}" ]]; then
        echo "${CC}"
        return
    fi
    for c in gcc cc clang; do
        if command -v "$c" >/dev/null 2>&1; then
            echo "$c"
            return
        fi
    done
    if [[ -n "${ZIGCC:-}" ]] && [[ -x "${ZIGCC}" ]]; then
        echo "${ZIGCC} cc"
        return
    fi
    echo ""
}

COMPILER="$(pick_cc)"
if [[ -z "${COMPILER}" ]]; then
    echo "未找到 C 编译器。请安装 gcc/clang，或用 ZIGCC=/path/to/zig 指定 zig。" >&2
    exit 1
fi

mkdir -p "${BUILD_DIR}"

SRC=()
while IFS= read -r f; do SRC+=("$f"); done < <(find \
    "${ROOT_DIR}/components/proto/src" \
    "${ROOT_DIR}/components/service/src" \
    "${ROOT_DIR}/components/service/config" \
    "${ROOT_DIR}/test" \
    -name '*.c' | sort)

echo "compiler : ${COMPILER}"
echo "sources  : ${#SRC[@]}"
echo "output   : ${BIN}"

# shellcheck disable=SC2086
${COMPILER} "${WARN_FLAGS[@]}" "${INC_FLAGS[@]}" "${SRC[@]}" -o "${BIN}"

"${BIN}"
