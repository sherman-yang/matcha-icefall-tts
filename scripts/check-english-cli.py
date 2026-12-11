#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
# Copyright (c) 2026 sherman-yang (matcha-icefall-tts)
"""Check a sherpa-onnx-offline-tts binary built with the espeak-oov patch.

Used for builds with the espeak-oov patch, which the PyPI wheel does not have.
Synthesizes, with matcha-icefall-zh-en:

  - every line of tests/zh-en-sentences.txt and tests/zh-en-passages.txt;
  - an English-only sentence of words that are in the upstream English lexicon;
  - an English sentence of words that are not (ChatGPT, Kubernetes, ...);
  - a sentence of symbols handled by the patch's Chinese symbol rules.

Fails if:
  - the binary fails on any line;
  - sherpa-onnx logs "OOV word skipped" for any token that contains an ASCII
    letter (English must never be skipped);
  - the English-only sentence yields less than 1 second of audio;
  - the symbol sentence, after the symbol rules and the rule FSTs, does not
    contain each expected reading (一百元, 百分之五十, 二十五摄氏度,
    "A at B dot com", "X dot I O slash A underscore B"), still contains the
    emoji, or contains two spaces in a row or a space next to Chinese
    punctuation (each would add a pause).

Writes to OUT_DIR: en-only.wav, en-oov.wav, symbols.wav,
test-sentences.wav and test-passages.wav (each line, 0.8 s apart).

Usage:
  check-english-cli.py BINARY MODEL_DIR VOCODER DATA_DIR OUT_DIR
"""

import os
import re
import subprocess
import sys
import tempfile
import wave

HERE = os.path.dirname(os.path.abspath(__file__))
TESTS = os.path.join(HERE, "..", "tests")

EN_ONLY = "machine learning, artificial intelligence, Paris."
EN_OOV = "ChatGPT runs on my iPhone, Kubernetes and WiFi."
SYMBOLS = "价格¥100，涨幅50%，温度25℃，邮箱 a@b.com，网址 https://x.io/a_b 😀"
SYMBOL_EXPECT = [
    "一百元",
    "百分之五十",
    "二十五摄氏度",
    "A at B dot com",
    "X dot I O slash A underscore B",
]
MIN_EN_SECONDS = 1.0


def main() -> None:
    if len(sys.argv) != 6:
        sys.exit(__doc__)
    binary, d, vocoder, data_dir, out_dir = sys.argv[1:]
    os.makedirs(out_dir, exist_ok=True)
    work = tempfile.mkdtemp()
    failures = []

    def say(text, path):
        cmd = [
            binary,
            f"--matcha-acoustic-model={d}/model-steps-3.onnx",
            f"--matcha-vocoder={vocoder}",
            f"--matcha-lexicon={d}/lexicon.txt",
            f"--matcha-tokens={d}/tokens.txt",
            f"--matcha-data-dir={data_dir}",
            f"--tts-rule-fsts={d}/phone-zh.fst,{d}/date-zh.fst,{d}/number-zh.fst",
            "--num-threads=2",
            "--debug=1",
            f"--output-filename={path}",
            text,
        ]
        r = subprocess.run(cmd, capture_output=True, text=True, errors="replace")
        log = r.stdout + r.stderr
        if r.returncode != 0:
            print(log[-4000:])
            sys.exit(f"sherpa-onnx-offline-tts failed for: {text[:60]}")
        with wave.open(path) as w:
            sec = w.getnframes() / w.getframerate()
        skipped = re.findall(r"OOV word skipped: '([^']*)'", log)
        english_skipped = [w for w in skipped if re.search(r"[A-Za-z]", w)]
        espeak = len(re.findall(r"espeak-ng OOV:", log))
        normalized = re.findall(r"After normalizing: (.*)", log)
        final_text = normalized[-1] if normalized else ""
        print(f"{os.path.basename(path)}: {sec:.2f}s, espeak-ng {espeak}, "
              f"skipped {skipped}  <- {text[:50]}")
        if english_skipped:
            failures.append(f"English skipped {english_skipped} in: {text[:60]}")
        return sec, final_text

    def concat(paths, out):
        frames, params = b"", None
        for p in paths:
            with wave.open(p) as w:
                if params is None:
                    params = w.getparams()
                frames += w.readframes(w.getnframes())
                frames += b"\x00\x00" * int(params.framerate * 0.8)
        with wave.open(out, "wb") as w:
            w.setparams(params)
            w.writeframes(frames)

    en, _ = say(EN_ONLY, os.path.join(out_dir, "en-only.wav"))
    if en < MIN_EN_SECONDS:
        failures.append(f"English-only sentence produced {en:.2f}s of audio")
    say(EN_OOV, os.path.join(out_dir, "en-oov.wav"))

    _, sym_text = say(SYMBOLS, os.path.join(out_dir, "symbols.wav"))
    print(f"    symbol sentence after normalization: {sym_text}")
    for want in SYMBOL_EXPECT:
        if want not in sym_text:
            failures.append(f"symbol sentence lacks {want!r}: {sym_text}")
    if "😀" in sym_text:
        failures.append("emoji was not removed from the symbol sentence")
    if "  " in sym_text or re.search(r" [，。！？；：、]|[，。！？；：、] ", sym_text):
        failures.append(f"extra spaces (pauses) in the symbol sentence: {sym_text!r}")

    for name in ("sentences", "passages"):
        lines = open(os.path.join(TESTS, f"zh-en-{name}.txt"),
                     encoding="utf-8").read().splitlines()
        paths = []
        for i, line in enumerate(lines, 1):
            p = os.path.join(work, f"{name}-{i}.wav")
            say(line, p)
            paths.append(p)
        concat(paths, os.path.join(out_dir, f"test-{name}.wav"))

    if failures:
        print("FAILED:")
        for f in failures:
            print("  " + f)
        sys.exit(1)
    print("All English and symbol checks passed.")


if __name__ == "__main__":
    main()
