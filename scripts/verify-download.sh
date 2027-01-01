#!/usr/bin/env bash
# SPDX-License-Identifier: GPL-3.0-or-later
# Copyright (c) 2026 sherman-yang (matcha-icefall-tts)
#
# Check a downloaded file against its SHA-256 in scripts/checksums.txt.
# Fails if it differs. A file without an entry (another model or ONNX Runtime
# version than the workflow's defaults) gives a warning and passes.
#
# Usage: scripts/verify-download.sh FILE [NAME]
#   NAME is the name in checksums.txt; default: the file's own name.
#
# Runs on macOS and Linux (needs sha256sum or shasum).

set -euo pipefail

if [ $# -lt 1 ] || [ $# -gt 2 ]; then
  echo "Usage: $0 FILE [NAME]" >&2
  exit 1
fi
file=$1
name=${2:-$(basename "$file")}
list="$(cd "$(dirname "$0")" && pwd -P)/checksums.txt"

if command -v sha256sum > /dev/null 2>&1; then
  have=$(sha256sum "$file" | cut -d ' ' -f 1)
else
  have=$(shasum -a 256 "$file" | cut -d ' ' -f 1)
fi
want=$(awk -v n="$name" '$1 !~ /^#/ && $2 == n { print $1 }' "$list")

if [ -z "$want" ]; then
  echo "::warning::$name has no entry in scripts/checksums.txt; its SHA-256 is $have"
elif [ "$have" != "$want" ]; then
  echo "::error::$name has SHA-256 $have, expected $want" >&2
  exit 1
else
  echo "$name: SHA-256 ok"
fi
