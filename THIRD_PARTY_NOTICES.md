# Third-party notices

This repository is licensed under the GNU General Public License v3.0 or later
(`LICENSE`). It contains code adapted from sherpa-onnx (Apache License 2.0,
`LICENSES/Apache-2.0.txt`), and the APKs it builds contain the third-party
components below.

## Code in this repository adapted from sherpa-onnx

sherpa-onnx — <https://github.com/k2-fsa/sherpa-onnx> — Apache License 2.0
(no NOTICE file). Copyright (c) Xiaomi Corporation and the sherpa-onnx
contributors.

| File in this repository | Adapted from (sherpa-onnx) | Changes |
|---|---|---|
| `patches/espeak-oov/cmake/espeak-ng.cmake` | `cmake/espeak-ng-for-piper.cmake` at commit `1a9d234ab` (the parent of `0b3647632`) | Fetches upstream espeak-ng by git commit and verifies it; renamed; function renamed |
| `patches/espeak-oov/espeak-oov.cc` | `sherpa-onnx/csrc/piper-phonemize-lexicon.cc` (`InitEspeak`; Copyright (c) 2022-2023 Xiaomi Corporation) and `sherpa-onnx/csrc/matcha-tts-lexicon.cc` (`kReplacements`, `ApplyReplacements`; Copyright (c) 2025 Xiaomi Corporation), commit `1a9d234ab` | Calls espeak-ng directly instead of through piper-phonemize; logs instead of exiting on failure; one word at a time |
| `scripts/add-english-lexicon.py` | The `kReplacements` table of `sherpa-onnx/csrc/matcha-tts-lexicon.cc` | Table rewritten in Python and applied to lexicon entries |
| `patches/espeak-oov/apply.py` | Modifies sherpa-onnx source files at build time (`CMakeLists.txt`, `sherpa-onnx/csrc/CMakeLists.txt`, `sherpa-onnx/csrc/offline-tts-matcha-impl.h`, `build-android-*.sh`, `android/SherpaOnnxTtsEngine/app/build.gradle.kts`, `TtsEngine.kt`) | The inserted code is described in `README.md` |

The sherpa-onnx source files that `apply.py` modifies are not stored in this
repository; the workflow checks them out from the sherpa-onnx tag given as
`ref` and modifies the runner's copy.

## Components in the built APKs

| Component | License | Source |
|---|---|---|
| sherpa-onnx (library and Android TTS engine app) | Apache License 2.0 | <https://github.com/k2-fsa/sherpa-onnx>, tag given as the workflow's `ref` (e.g. `v2.0.4`) |
| espeak-ng (library and `espeak-ng-data`) | GNU GPL v3.0 or later | <https://github.com/espeak-ng/espeak-ng>, commit pinned in `patches/espeak-oov/cmake/espeak-ng.cmake` |
| ONNX Runtime | MIT | <https://github.com/microsoft/onnxruntime>, version used by the sherpa-onnx tag |
| matcha-icefall-zh-en acoustic model (`model-steps-3.onnx`, `lexicon.txt`, `tokens.txt`, rule FSTs) | Apache License 2.0 (as stated on ModelScope) | <https://modelscope.cn/models/dengcunqin/matcha_tts_zh_en_20251010>; packaged by sherpa-onnx as `tts-models/matcha-icefall-zh-en.tar.bz2` |
| `vocos-16khz-univ.onnx` vocoder | Apache License 2.0 (as stated on ModelScope; the same file, SHA-256 `b599142a1fb8ff03de3e…`, is in the model repository above) | <https://modelscope.cn/models/dengcunqin/matcha_tts_zh_en_20251010>; also `vocoder-models/vocos-16khz-univ.onnx` in sherpa-onnx releases. The Vocos architecture is from <https://github.com/charactr-platform/vocos> (MIT) |

Because espeak-ng is GPL-3.0-or-later, an APK built with `espeak_oov` is
distributed under the GNU GPL v3.0 or later. Its Corresponding Source is this
repository at the commit named in the release notes, plus the sherpa-onnx tag
and espeak-ng commit named there.

The model card on ModelScope does not say which data the model and vocoder
were trained on.
