#!/usr/bin/env bash
#
# Build the English-only espeak-ng-data that matches the espeak-ng commit
# pinned in patches/espeak-oov/cmake/espeak-ng-for-piper.cmake.
#
# The espeak-ng library and its compiled data must come from the same source,
# so the APK cannot keep the espeak-ng-data shipped inside the model package.
# This script downloads the pinned source, checks its SHA-256, builds espeak-ng
# (which compiles espeak-ng-data) and copies only the files that voice en-us
# needs. The matcha zh-en model reads Chinese from its own lexicon, so no other
# language data is used.
#
# Usage: scripts/build-espeak-ng-data.sh OUT_DIR
#   OUT_DIR is created and receives the espeak-ng-data files (not a
#   subdirectory named espeak-ng-data).
#
# Runs on macOS and Linux (needs curl, unzip, cmake and a C/C++ compiler).

set -euo pipefail

if [ $# -ne 1 ]; then
  echo "Usage: $0 OUT_DIR" >&2
  exit 1
fi
out_dir=$1

here=$(cd "$(dirname "$0")" && pwd -P)
cmake_file="$here/../patches/espeak-oov/cmake/espeak-ng-for-piper.cmake"

url=$(sed -n -E 's/^ *set\(espeak_ng_URL +"(https:[^"]+)"\).*/\1/p' "$cmake_file" | head -n 1)
want_sha=$(sed -n -E 's/^ *set\(espeak_ng_HASH +"SHA256=([0-9a-f]+)"\).*/\1/p' "$cmake_file" | head -n 1)
if [ -z "$url" ] || [ -z "$want_sha" ]; then
  echo "Could not read espeak_ng_URL / espeak_ng_HASH from $cmake_file" >&2
  exit 1
fi

sha256_of() {
  if command -v sha256sum > /dev/null 2>&1; then
    sha256sum "$1" | cut -d ' ' -f 1
  else
    shasum -a 256 "$1" | cut -d ' ' -f 1
  fi
}

ncpu=$(getconf _NPROCESSORS_ONLN 2>/dev/null || echo 2)
work=$(mktemp -d 2>/dev/null || mktemp -d -t espeak-ng-data)
trap 'rm -rf "$work"' EXIT

echo "espeak-ng source: $url"
curl -sSL -o "$work/src.zip" "$url"
got_sha=$(sha256_of "$work/src.zip")
if [ "$got_sha" != "$want_sha" ]; then
  echo "SHA-256 mismatch: got $got_sha, want $want_sha" >&2
  exit 1
fi

unzip -q "$work/src.zip" -d "$work/src"
src=$(find "$work/src" -mindepth 1 -maxdepth 1 -type d | head -n 1)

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
