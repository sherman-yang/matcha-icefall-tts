#!/usr/bin/env bash
# SPDX-License-Identifier: GPL-3.0-or-later
# Copyright (c) 2026 sherman-yang (matcha-icefall-tts)
#
# Print the GitHub Release notes for the APKs of one build: build inputs, each
# APK's model weights, size and SHA-256, the license, and where the
# Corresponding Source is.
#
# Usage: scripts/release-notes.sh APK [APK ...] > notes.md
#
# An APK whose file name ends in -int8.apk has int8 model weights; one that
# ends in -fp32.apk has the original weights.
#
# Reads these environment variables (the workflow sets all of them):
#   APP_VERSION, REF, MODEL_DIR, ABI, ENGLISH_LEXICON, ESPEAK_OOV,
#   ONNXRUNTIME_VERSION                                 workflow inputs
#   REPO_URL   e.g. https://github.com/sherman-yang/matcha-icefall-tts
#   COMMIT     this repository's commit that built the APK
#   RUN_URL    URL of the workflow run
#
# The APK is treated as containing espeak-ng (and so as GPL) when its
# libsherpa-onnx-jni.so references espeak.
#
# Runs on macOS and Linux (needs unzip, strings and sha256sum or shasum).

set -euo pipefail

if [ $# -lt 1 ]; then
  echo "Usage: $0 APK [APK ...] > notes.md" >&2
  exit 1
fi
: "${APP_VERSION:?}" "${REF:?}" "${MODEL_DIR:?}" "${ABI:?}" "${ENGLISH_LEXICON:?}" "${ESPEAK_OOV:?}" "${ONNXRUNTIME_VERSION:?}"
: "${REPO_URL:?}" "${COMMIT:?}" "${RUN_URL:?}"

here=$(cd "$(dirname "$0")" && pwd -P)
cmake_file="$here/../patches/espeak-oov/cmake/espeak-ng.cmake"

sha256() {
  if command -v sha256sum > /dev/null 2>&1; then
    sha256sum "$1" | cut -d ' ' -f 1
  else
    shasum -a 256 "$1" | cut -d ' ' -f 1
  fi
}

apk_rows=""
both_note=""
if [ $# -gt 1 ]; then
  both_note="
Choose what you need: int8 uses less memory, is faster and its models are about
60% smaller; fp32 sounds better. Both have the
same package name, so only one can be installed at a time.
"
fi
espeak_refs=0
for apk in "$@"; do
  name=$(basename "$apk")
  case "$name" in
    *-int8.apk) weights=int8 ;;
    *) weights=fp32 ;;
  esac
  mb=$(awk -v b="$(wc -c < "$apk")" 'BEGIN { printf "%.1f", b / 1048576 }')
  apk_rows="$apk_rows| \`$name\` | $weights | $mb MB | \`$(sha256 "$apk")\` |
"
  n=$(unzip -p "$apk" "lib/$ABI/libsherpa-onnx-jni.so" | strings | grep -ci espeak || true)
  [ "$n" -gt "$espeak_refs" ] && espeak_refs=$n
done

espeak_line=""
if [ "$ESPEAK_OOV" = "true" ]; then
  espeak_repo=$(sed -n -E 's/^ *set\(espeak_ng_GIT_REPOSITORY +"([^"]+)"\).*/\1/p' "$cmake_file" | head -n 1)
  espeak_commit=$(sed -n -E 's/^ *set\(espeak_ng_GIT_COMMIT +"([0-9a-f]{40})"\).*/\1/p' "$cmake_file" | head -n 1)
  espeak_web=${espeak_repo%.git}
  espeak_line="- espeak-ng \`${espeak_commit:0:7}\`: ${espeak_web}/tree/${espeak_commit}"
elif [ "$espeak_refs" -gt 0 ]; then
  espeak_line="- espeak-ng: the version pinned by sherpa-onnx \`$REF\` (\`cmake/espeak-ng-for-piper.cmake\` in that tag)"
fi

if [ "$MODEL_DIR" = "matcha-icefall-zh-en" ]; then
  cat <<EOF
matcha-icefall-tts is an offline text-to-speech engine for Android that reads
mixed Chinese and English text and Markdown, such as answers from ChatGPT or
Claude, without reading the symbols aloud. Install the APK whose name ends in
\`-int8\` to save memory, or the one that ends in \`-fp32\` for better
sound. What changed: $REPO_URL/blob/$COMMIT/CHANGELOG.md

EOF
fi

cat <<EOF
sherpa-onnx Android TTS engine APKs for \`$MODEL_DIR\`, built by $RUN_URL

| APK | Model weights | Size | SHA-256 |
|---|---|---|---|
$apk_rows$both_note
| Input | Value |
|---|---|
| version | \`$APP_VERSION\` |
| sherpa-onnx ref | \`$REF\` |
| model_dir | \`$MODEL_DIR\` |
| abi | \`$ABI\` |
| english_lexicon | \`$ENGLISH_LEXICON\` |
| espeak_oov | \`$ESPEAK_OOV\` |
| onnxruntime_version | \`$ONNXRUNTIME_VERSION\` |
| this repo commit | \`$COMMIT\` |

## License
EOF

if [ "$espeak_refs" -gt 0 ]; then
  cat <<EOF

These APKs contain espeak-ng (GPL-3.0-or-later), so they are distributed under the
GNU General Public License v3.0 or later. Its Corresponding Source:

- This repository at \`${COMMIT:0:7}\`: $REPO_URL/tree/$COMMIT
- sherpa-onnx \`$REF\`: https://github.com/k2-fsa/sherpa-onnx/tree/$REF
$espeak_line
EOF
else
  cat <<EOF

These APKs contain no espeak-ng and no code from this repository; their
components are under the Apache License 2.0 and the MIT license. Source:

- sherpa-onnx \`$REF\`: https://github.com/k2-fsa/sherpa-onnx/tree/$REF
- This repository's build setup at \`${COMMIT:0:7}\`: $REPO_URL/tree/$COMMIT
EOF
fi

cat <<EOF

\`LICENSE\` (GPL-3.0), \`THIRD_PARTY_NOTICES.md\` (every component, its
version, copyright and license) and the license texts from \`LICENSES/\`
(Apache-2.0, MPL-2.0, the Unicode data license, ONNX Runtime's third-party
notices, and the MIT/BSD texts of ONNX Runtime, nlohmann/json, utf8proc,
KISS FFT, hclust-cpp, darts-clone, libc++ and pypinyin) are attached.

## Install

Uninstall an official sherpa-onnx TTS engine first (different signing key);
releases from this repository install over each other. The \`.wav\` files are
the test sentences and the Markdown text from this build's check, ending in \`-fp32\` or
\`-int8\` for the models that spoke them.
EOF
