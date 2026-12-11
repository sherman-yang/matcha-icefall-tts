#!/usr/bin/env bash
# SPDX-License-Identifier: GPL-3.0-or-later
# Copyright (c) 2026 sherman-yang (matcha-icefall-tts)
#
# Print the GitHub Release notes for a built APK: build inputs, the APK's
# SHA-256, the license, and where its Corresponding Source is.
#
# Usage: scripts/release-notes.sh APK > notes.md
#
# Reads these environment variables (the workflow sets all of them):
#   REF, MODEL_DIR, ABI, ENGLISH_LEXICON, ESPEAK_OOV,
#   ONNXRUNTIME_VERSION, MODEL_PRECISION                workflow inputs
#   REPO_URL   e.g. https://github.com/sherman-yang/matcha-icefall-tts
#   COMMIT     this repository's commit that built the APK
#   RUN_URL    URL of the workflow run
#
# The APK is treated as containing espeak-ng (and so as GPL) when its
# libsherpa-onnx-jni.so references espeak.
#
# Runs on macOS and Linux (needs unzip, strings and sha256sum or shasum).

set -euo pipefail

if [ $# -ne 1 ]; then
  echo "Usage: $0 APK > notes.md" >&2
  exit 1
fi
apk=$1
: "${REF:?}" "${MODEL_DIR:?}" "${ABI:?}" "${ENGLISH_LEXICON:?}" "${ESPEAK_OOV:?}" "${ONNXRUNTIME_VERSION:?}" "${MODEL_PRECISION:?}"
: "${REPO_URL:?}" "${COMMIT:?}" "${RUN_URL:?}"

here=$(cd "$(dirname "$0")" && pwd -P)
cmake_file="$here/../patches/espeak-oov/cmake/espeak-ng.cmake"

if command -v sha256sum > /dev/null 2>&1; then
  sha=$(sha256sum "$apk" | cut -d ' ' -f 1)
else
  sha=$(shasum -a 256 "$apk" | cut -d ' ' -f 1)
fi

espeak_refs=$(unzip -p "$apk" "lib/$ABI/libsherpa-onnx-jni.so" | strings | grep -ci espeak || true)

espeak_line=""
if [ "$ESPEAK_OOV" = "true" ]; then
  espeak_repo=$(sed -n -E 's/^ *set\(espeak_ng_GIT_REPOSITORY +"([^"]+)"\).*/\1/p' "$cmake_file" | head -n 1)
  espeak_commit=$(sed -n -E 's/^ *set\(espeak_ng_GIT_COMMIT +"([0-9a-f]{40})"\).*/\1/p' "$cmake_file" | head -n 1)
  espeak_web=${espeak_repo%.git}
  espeak_line="- espeak-ng \`${espeak_commit:0:7}\`: ${espeak_web}/tree/${espeak_commit}"
elif [ "$espeak_refs" -gt 0 ]; then
  espeak_line="- espeak-ng: the version pinned by sherpa-onnx \`$REF\` (\`cmake/espeak-ng-for-piper.cmake\` in that tag)"
fi

cat <<EOF
sherpa-onnx Android TTS engine APK for \`$MODEL_DIR\`, built by $RUN_URL

| Input | Value |
|---|---|
| sherpa-onnx ref | \`$REF\` |
| model_dir | \`$MODEL_DIR\` |
| abi | \`$ABI\` |
| english_lexicon | \`$ENGLISH_LEXICON\` |
| espeak_oov | \`$ESPEAK_OOV\` |
| onnxruntime_version | \`$ONNXRUNTIME_VERSION\` |
| model weights | \`$MODEL_PRECISION\` |
| this repo commit | \`$COMMIT\` |

APK SHA-256: \`$sha\`

## License
EOF

if [ "$espeak_refs" -gt 0 ]; then
  cat <<EOF

This APK contains espeak-ng (GPL-3.0-or-later), so it is distributed under the
GNU General Public License v3.0 or later. Its Corresponding Source:

- This repository at \`${COMMIT:0:7}\`: $REPO_URL/tree/$COMMIT
- sherpa-onnx \`$REF\`: https://github.com/k2-fsa/sherpa-onnx/tree/$REF
$espeak_line
EOF
else
  cat <<EOF

This APK contains no espeak-ng and no code from this repository; its
components are under the Apache License 2.0 and the MIT license. Source:

- sherpa-onnx \`$REF\`: https://github.com/k2-fsa/sherpa-onnx/tree/$REF
- This repository's build setup at \`${COMMIT:0:7}\`: $REPO_URL/tree/$COMMIT
EOF
fi

cat <<EOF

\`LICENSE\` (GPL-3.0), \`THIRD_PARTY_NOTICES.md\` (every component, its
version, copyright and license) and the license texts from \`LICENSES/\`
(Apache-2.0, MPL-2.0 and the MIT/BSD texts of ONNX Runtime, nlohmann/json,
utf8proc, KISS FFT and hclust-cpp) are attached.

## Install

Uninstall an official sherpa-onnx TTS engine first (different signing key);
releases from this repository install over each other. The \`.wav\` files are
the test sentences from this build's English check.
EOF
