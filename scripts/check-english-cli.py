#!/usr/bin/env python3
"""Check English with a sherpa-onnx-offline-tts binary built from patched source.

Used for builds with the espeak-oov patch, which the PyPI wheel does not have.
Synthesizes three sentences with matcha-icefall-zh-en and writes them to
OUT_DIR:

  zh-en-mixed.wav  mixed Chinese + English
  en-only.wav      English words that are in the lexicon
  en-oov.wav       English words that are not in the upstream English lexicon

Fails if the English-only sentence yields less than 1 second of audio, or if
sherpa-onnx logs any "OOV word skipped" line for the en-oov sentence (that
sentence must be read through the espeak-ng fallback).

Usage:
  check-english-cli.py BINARY MODEL_DIR VOCODER DATA_DIR OUT_DIR
"""

import os
import subprocess
import sys
import wave

MIXED = "我最近在学习machine learning，计划去Paris欣赏埃菲尔铁塔。"
EN_ONLY = "machine learning, artificial intelligence, Paris."
EN_OOV = "ChatGPT runs on my iPhone, Kubernetes and WiFi."
MIN_EN_SECONDS = 1.0


def main() -> None:
    if len(sys.argv) != 6:
        sys.exit(__doc__)
    binary, d, vocoder, data_dir, out_dir = sys.argv[1:]
    os.makedirs(out_dir, exist_ok=True)

    def say(text: str, name: str):
        path = os.path.join(out_dir, name)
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
        r = subprocess.run(cmd, capture_output=True, text=True)
        log = r.stdout + r.stderr
        if r.returncode != 0:
            print(log[-4000:])
            sys.exit(f"sherpa-onnx-offline-tts failed for {name}")
        with wave.open(path) as w:
            sec = w.getnframes() / w.getframerate()
        skipped = [l for l in log.splitlines() if "OOV word skipped" in l]
        espeak = [l for l in log.splitlines() if "espeak-ng OOV:" in l]
        print(f"{name}: {sec:.2f}s, OOV skipped {len(skipped)}, espeak-ng {len(espeak)}  <- {text}")
        for l in skipped + espeak:
            print("   ", l.strip())
        return sec, skipped

    say(MIXED, "zh-en-mixed.wav")
    en, _ = say(EN_ONLY, "en-only.wav")
    _, oov_skipped = say(EN_OOV, "en-oov.wav")

    if en < MIN_EN_SECONDS:
        sys.exit(f"English-only sentence produced {en:.2f}s of audio: English is not spoken")
    if oov_skipped:
        sys.exit("words missing from the lexicon were skipped: espeak-ng fallback is not working")


if __name__ == "__main__":
    main()
