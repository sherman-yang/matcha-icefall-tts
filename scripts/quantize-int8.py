#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
# Copyright (c) 2026 sherman-yang (matcha-icefall-tts)
"""Quantize ONNX models to int8 in place (dynamic quantization, int8 weights).

Usage: quantize-int8.py MODEL.onnx [MODEL.onnx ...]

Used by the workflow's int8 build for the matcha acoustic model and the vocos
vocoder. Each file is replaced by onnxruntime.quantization.quantize_dynamic
with weight_type=QInt8 on every supported operator; the original metadata is
copied back (sherpa-onnx reads it) and a "quantization" entry records the
change, as the models' Apache License 2.0 asks of modified files.

Needs the onnx and onnxruntime Python packages; the workflow pins the
versions it installs.
"""

import os
import sys

import onnx
from onnxruntime.quantization import QuantType, quantize_dynamic

NOTE = (
    "int8 dynamic quantization (onnxruntime quantize_dynamic, QInt8 weights) "
    "by matcha-icefall-tts scripts/quantize-int8.py; "
    "modified from the original float32 model"
)


def quantize(path):
    src = onnx.load(path)
    if any(p.key == "quantization" for p in src.metadata_props):
        sys.exit(f"{path}: already has a 'quantization' metadata entry")
    tmp = path + ".int8.tmp"
    quantize_dynamic(path, tmp, weight_type=QuantType.QInt8)
    out = onnx.load(tmp)
    del out.metadata_props[:]
    for p in src.metadata_props:
        out.metadata_props.add(key=p.key, value=p.value)
    out.metadata_props.add(key="quantization", value=NOTE)
    onnx.save(out, path)
    os.remove(tmp)
    before = src.ByteSize() / 1048576
    after = os.path.getsize(path) / 1048576
    print(f"{path}: {before:.1f} MB -> {after:.1f} MB (int8)")


def main():
    if len(sys.argv) < 2:
        sys.exit(__doc__)
    for path in sys.argv[1:]:
        quantize(path)


if __name__ == "__main__":
    main()
