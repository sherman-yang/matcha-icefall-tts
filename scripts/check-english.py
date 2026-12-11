#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
# Copyright (c) 2026 sherman-yang (matcha-icefall-tts)
"""Synthesize test sentences with matcha-icefall-zh-en and check English is spoken.

Writes zh-en-mixed.wav and en-only.wav to OUT_DIR and exits non-zero if the
English-only sentence yields less than 1 second of audio.

Usage:
  check-english.py MODEL_DIR VOCODER OUT_DIR [--lexicon PATH] [--data-dir PATH]

--data-dir is for sherpa-onnx < 2.0 (espeak-ng); --lexicon defaults to
MODEL_DIR/lexicon.txt.
"""

import argparse
import array
import os
import wave

import sherpa_onnx

MIXED = "我最近在学习machine learning，计划去Paris欣赏埃菲尔铁塔。"
EN_ONLY = "machine learning, artificial intelligence, Paris."
MIN_EN_SECONDS = 1.0


def main() -> None:
    p = argparse.ArgumentParser()
    p.add_argument("model_dir")
    p.add_argument("vocoder")
    p.add_argument("out_dir")
    p.add_argument("--lexicon")
    p.add_argument("--data-dir")
    args = p.parse_args()

    d = args.model_dir
    matcha = dict(
        acoustic_model=f"{d}/model-steps-3.onnx",
        vocoder=args.vocoder,
        lexicon=args.lexicon or f"{d}/lexicon.txt",
        tokens=f"{d}/tokens.txt",
    )
    if args.data_dir:
        matcha["data_dir"] = args.data_dir

    config = sherpa_onnx.OfflineTtsConfig(
        model=sherpa_onnx.OfflineTtsModelConfig(
            matcha=sherpa_onnx.OfflineTtsMatchaModelConfig(**matcha),
            num_threads=2,
            debug=True,
        ),
        rule_fsts=f"{d}/phone-zh.fst,{d}/date-zh.fst,{d}/number-zh.fst",
    )
    if not config.validate():
        raise SystemExit("invalid TTS config")
    tts = sherpa_onnx.OfflineTts(config)
    os.makedirs(args.out_dir, exist_ok=True)

    def say(text: str, name: str) -> float:
        audio = tts.generate(text, sid=0, speed=1.0)
        pcm = array.array(
            "h", (max(-32768, min(32767, int(x * 32767))) for x in audio.samples)
        )
        path = os.path.join(args.out_dir, name)
        with wave.open(path, "wb") as w:
            w.setnchannels(1)
            w.setsampwidth(2)
            w.setframerate(audio.sample_rate)
            w.writeframes(pcm.tobytes())
        sec = len(audio.samples) / audio.sample_rate
        print(f"{name}: {sec:.2f}s  <- {text}", flush=True)
        return sec

    say(MIXED, "zh-en-mixed.wav")
    en = say(EN_ONLY, "en-only.wav")
    if en < MIN_EN_SECONDS:
        raise SystemExit(
            f"English-only sentence produced {en:.2f}s of audio: English is not spoken"
        )


if __name__ == "__main__":
    main()
