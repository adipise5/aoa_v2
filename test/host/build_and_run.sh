#!/usr/bin/env bash
set -euo pipefail

# Build and run the host simulator without CMake.
# Usage: ./build_and_run.sh

ROOT_DIR="$(cd "$(dirname "$0")/../.." && pwd)"
OUT_BIN="$ROOT_DIR/test/host/aoa_host_sim"

echo "Collecting sources from project..."

SRCS_ARRAY=()
while IFS= read -r f; do SRCS_ARRAY+=("$f"); done < <(find "$ROOT_DIR/main" -name '*.c' -print)
TMP=()
while IFS= read -r f; do TMP+=("$f"); done < <(find "$ROOT_DIR/components" -name '*.c' -print)
SRCS_ARRAY+=("${TMP[@]}")
SRCS_ARRAY+=("$ROOT_DIR/test/host/host_entry.c")
SRCS_ARRAY+=("$ROOT_DIR/test/host/../host_shims/host_freertos.c")
SRCS_ARRAY+=("$ROOT_DIR/test/host/../host_shims/esp_timer.c")
SRCS_ARRAY+=("$ROOT_DIR/test/host/../host_shims/host_uart.c")

echo "Compiling to $OUT_BIN"

# collect include dirs for component includes
INCLUDES=("-I$ROOT_DIR" "-I$ROOT_DIR/main" "-I$ROOT_DIR/components" "-I$ROOT_DIR/test/host/../host_shims" "-I$ROOT_DIR/test/host/../host_shims/freertos" "-I$ROOT_DIR/test/host/../host_shims/driver")
while IFS= read -r d; do
	INCLUDES+=("-I$d")
done < <(find "$ROOT_DIR/components" -type d -name include -print)

gcc -std=c11 -g -O0 "${INCLUDES[@]}" -pthread "${SRCS_ARRAY[@]}" -o "$OUT_BIN"

echo "Build complete. Running simulator..."
"$OUT_BIN"
