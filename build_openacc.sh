#!/usr/bin/env bash
set -euo pipefail

SCRIPT_DIR="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)"
cd "$SCRIPT_DIR"

source "$SCRIPT_DIR/load_modules.sh" openacc

if ! command -v cmake >/dev/null 2>&1; then
    echo "cmake was not found; load the CMake module or install CMake." >&2
    exit 1
fi

if ! command -v "$CC" >/dev/null 2>&1 || ! command -v "$CXX" >/dev/null 2>&1; then
    echo "OpenACC requires the nvc and nvc++ compilers; load the NVHPC module." >&2
    exit 1
fi

cmake -S "$SCRIPT_DIR" -B "$SCRIPT_DIR/build-openacc" \
    -DACCEL_BACKEND=openacc \
    -DCMAKE_C_COMPILER="$CC" \
    -DCMAKE_CXX_COMPILER="$CXX"
cmake --build "$SCRIPT_DIR/build-openacc" --parallel 8