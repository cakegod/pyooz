#!/usr/bin/env bash
# Optional arguments are paths to paired .ooz and .bin files without suffixes.
set -euo pipefail
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
src=ooz/dep/ooz
for sanitizer in thread address undefined; do
    echo "Checking $sanitizer"
    "${CXX:-g++}" -std=c++17 -O1 -g -pthread -fno-omit-frame-pointer \
        -fsanitize="$sanitizer" -DOOZ_BUILD_DLL=1 -I"$src/simde" \
        tests/native.cpp "$src"/{kraken,bitknit,lzna}.cpp -o "$work/check"
    UBSAN_OPTIONS=halt_on_error=1 ASAN_OPTIONS=detect_leaks=1 "$work/check" "$@"
done
