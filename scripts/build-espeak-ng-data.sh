#!/usr/bin/env bash
# SPDX-License-Identifier: GPL-3.0-or-later
# Copyright (c) 2026 sherman-yang (matcha-icefall-tts)
#
# Build the English-only espeak-ng-data that matches the espeak-ng commit
# pinned in patches/espeak-oov/cmake/espeak-ng.cmake.
#
# The espeak-ng library and its compiled data must come from the same source,
# so the APK cannot keep the espeak-ng-data shipped inside the model package.
# This script fetches the pinned commit with git, verifies the checked-out
# commit, builds espeak-ng (which compiles espeak-ng-data) and copies only the
# files that voice en-us needs. The matcha zh-en model reads Chinese from its
# own lexicon, so no other language data is used.
#
# Usage: scripts/build-espeak-ng-data.sh OUT_DIR
#   OUT_DIR is created and receives the espeak-ng-data files (not a
#   subdirectory named espeak-ng-data).
#
# Runs on macOS and Linux (needs git, cmake and a C/C++ compiler).

set -euo pipefail

if [ $# -ne 1 ]; then
  echo "Usage: $0 OUT_DIR" >&2
  exit 1
fi
out_dir=$1

here=$(cd "$(dirname "$0")" && pwd -P)
cmake_file="$here/../patches/espeak-oov/cmake/espeak-ng.cmake"

repo=$(sed -n -E 's/^ *set\(espeak_ng_GIT_REPOSITORY +"([^"]+)"\).*/\1/p' "$cmake_file" | head -n 1)
commit=$(sed -n -E 's/^ *set\(espeak_ng_GIT_COMMIT +"([0-9a-f]{40})"\).*/\1/p' "$cmake_file" | head -n 1)
if [ -z "$repo" ] || [ -z "$commit" ]; then
  echo "Could not read espeak_ng_GIT_REPOSITORY / espeak_ng_GIT_COMMIT from $cmake_file" >&2
  exit 1
fi

ncpu=$(getconf _NPROCESSORS_ONLN 2>/dev/null || echo 2)
work=$(mktemp -d 2>/dev/null || mktemp -d -t espeak-ng-data)
trap 'rm -rf "$work"' EXIT

echo "espeak-ng source: $repo @ $commit"
src="$work/src"
git init -q "$src"
git -C "$src" fetch -q --depth 1 "$repo" "$commit"
git -C "$src" checkout -q FETCH_HEAD
head=$(git -C "$src" rev-parse HEAD)
if [ "$head" != "$commit" ]; then
  echo "espeak-ng checkout is $head, expected $commit" >&2
  exit 1
fi

cmake -S "$src" -B "$work/build" \
  -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_POLICY_VERSION_MINIMUM=3.5 \
  -DUSE_ASYNC=OFF \
  -DUSE_MBROLA=OFF \
  -DUSE_LIBSONIC=OFF \
  -DUSE_LIBPCAUDIO=OFF \
  -DUSE_KLATT=OFF \
  -DUSE_SPEECHPLAYER=OFF \
  -DBUILD_TESTING=OFF > "$work/configure.log" 2>&1 || { cat "$work/configure.log" >&2; exit 1; }
cmake --build "$work/build" -j "$ncpu" > "$work/build.log" 2>&1 || { tail -n 50 "$work/build.log" >&2; exit 1; }

data="$work/build/espeak-ng-data"
files="phontab phonindex phondata intonations en_dict lang/gmw/en lang/gmw/en-US"

mkdir -p "$out_dir/lang/gmw"
for f in $files; do
  if [ ! -f "$data/$f" ]; then
    echo "Missing $data/$f after the build" >&2
    exit 1
  fi
  cp "$data/$f" "$out_dir/$f"
done

echo "English-only espeak-ng-data written to $out_dir:"
(cd "$out_dir" && find . -type f | sort)
