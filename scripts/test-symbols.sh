#!/usr/bin/env bash
# SPDX-License-Identifier: GPL-3.0-or-later
# Copyright (c) 2026 sherman-yang (matcha-icefall-tts)
#
# Build and run tests/symbols_test.cc.
#
# Usage: scripts/test-symbols.sh COMPILER [FLAG ...]
#   scripts/test-symbols.sh g++
#   scripts/test-symbols.sh clang++ -stdlib=libc++   # the library Android uses
#
# Runs on macOS and Linux.

set -euo pipefail

if [ $# -lt 1 ]; then
  echo "Usage: $0 COMPILER [FLAG ...]" >&2
  exit 1
fi

root=$(cd "$(dirname "$0")/.." && pwd -P)
build="$root/build/symbols-test"
include="$build/include/sherpa-onnx/csrc"
rm -rf "$build"
mkdir -p "$include"
cp "$root"/tests/include/sherpa-onnx/csrc/*.h "$root/patches/espeak-oov/zh-en-symbols.h" "$include/"

"$@" -std=c++17 -O1 -Wall -Wextra -I "$build/include" \
  "$root/patches/espeak-oov/zh-en-symbols.cc" "$root/tests/symbols_test.cc" \
  -o "$build/symbols_test"
"$build/symbols_test"
