# Third-party notices

This repository is licensed under the GNU General Public License v3.0 or later
([`LICENSE`](LICENSE)). It contains code adapted from sherpa-onnx (Apache
License 2.0), and the APKs it builds contain the third-party components below.
The license texts are in [`LICENSES/`](LICENSES); every GitHub Release attaches
`LICENSE`, this file and the whole `LICENSES/` folder.

## Code in this repository adapted from sherpa-onnx

sherpa-onnx — <https://github.com/k2-fsa/sherpa-onnx> — Apache License 2.0
([`LICENSES/Apache-2.0.txt`](LICENSES/Apache-2.0.txt)); the project has no
NOTICE file. Copyright Xiaomi Corporation and the sherpa-onnx contributors.
"Commit `1a9d234ab`" below is the parent of upstream commit `0b3647632`, the
last state with espeak-ng.

| File in this repository | Adapted from (sherpa-onnx, commit `1a9d234ab`) | Changes |
|---|---|---|
| `patches/espeak-oov/cmake/espeak-ng.cmake` | `cmake/espeak-ng-for-piper.cmake` | Fetches upstream espeak-ng by git commit and verifies it; file and function renamed |
| `patches/espeak-oov/espeak-oov.cc` | `InitEspeak` in `sherpa-onnx/csrc/piper-phonemize-lexicon.cc` (Copyright (c) 2022-2023 Xiaomi Corporation); `kReplacements` and `ApplyReplacements` in `sherpa-onnx/csrc/matcha-tts-lexicon.cc` (Copyright (c) 2025 Xiaomi Corporation) | Calls espeak-ng directly; logs instead of exiting on failure; one word at a time |
| `scripts/add-english-lexicon.py` | The `kReplacements` table of `sherpa-onnx/csrc/matcha-tts-lexicon.cc` | Rewritten in Python and applied to lexicon entries |
| `patches/espeak-oov/apply.py` (the Kotlin it inserts: `espeakDataDir`, `copyAssetDir`) | `copyDataDir`, `copyAssets` and `copyFile` in `android/SherpaOnnxTtsEngine/app/src/main/java/com/k2fsa/sherpa/onnx/tts/engine/TtsEngine.kt` | Rewritten; copies once per install or update; returns the absolute data path |

`patches/espeak-oov/apply.py` also modifies these sherpa-onnx files at build
time: `CMakeLists.txt`, `sherpa-onnx/csrc/CMakeLists.txt`,
`sherpa-onnx/csrc/offline-tts-matcha-impl.h`, `build-android-*.sh`,
`cmake/kissfft.cmake`, `cmake/simple-sentencepiece.cmake`,
`android/SherpaOnnxTtsEngine/app/build.gradle.kts`, `TtsEngine.kt` and
`MainActivity.kt`. Those files are not stored in this repository; the workflow
checks them out from the sherpa-onnx tag given as `ref` and modifies the
runner's copy. The changes are described at the top of
`patches/espeak-oov/apply.py`.

## Components in the built APKs

Versions are those of an APK built from sherpa-onnx `v2.0.4` with the
workflow's defaults: dependency versions come from that tag's `cmake/*.cmake`,
except ONNX Runtime (the `onnxruntime_version` input), KISS FFT and
simple-sentencepiece (pinned by `patches/espeak-oov/apply.py`).

### Native code (`libsherpa-onnx-jni.so`, `libonnxruntime.so`)

| Component | Version | License | Copyright | Source |
|---|---|---|---|---|
| sherpa-onnx | `v2.0.4` | Apache-2.0 | Xiaomi Corporation and contributors | <https://github.com/k2-fsa/sherpa-onnx> |
| espeak-ng | commit `fe4ad0a` | GPL-3.0-or-later ([`LICENSE`](LICENSE)); its Unicode character data is under the Unicode data license ([`LICENSES/espeak-ng-COPYING.UCD.txt`](LICENSES/espeak-ng-COPYING.UCD.txt)) | Copyright (C) 2005 to 2013 Jonathan Duddington; Copyright (C) 2013-2017 Reece H. Dunn; and contributors; Unicode data: Copyright © 1991-2018 Unicode, Inc. | <https://github.com/espeak-ng/espeak-ng> |
| ONNX Runtime (prebuilt Android library) | `1.32.0` | MIT ([`LICENSES/onnxruntime-MIT.txt`](LICENSES/onnxruntime-MIT.txt)); the notices of its bundled third-party components are in [`LICENSES/onnxruntime-ThirdPartyNotices.txt`](LICENSES/onnxruntime-ThirdPartyNotices.txt), a copy of [ThirdPartyNotices.txt at v1.32.0](https://github.com/microsoft/onnxruntime/blob/v1.32.0/ThirdPartyNotices.txt) | Microsoft Corporation | <https://github.com/microsoft/onnxruntime>, binary from <https://github.com/csukuangfj/onnxruntime-libs/releases/tag/v1.32.0> |
| kaldi-native-fbank | `v1.24.0` | Apache-2.0 | see the project's LICENSE | <https://github.com/csukuangfj/kaldi-native-fbank> |
| kaldi_native_io | `v1.23.2` | Apache-2.0 (Kaldi legal notices) | see the project's LICENSE | <https://github.com/csukuangfj/kaldi_native_io> |
| kaldi-decoder | `v0.6.5` | Apache-2.0 | see the project's LICENSE | <https://github.com/k2-fsa/kaldi-decoder> |
| kaldi-hmm-gmm | `v1.4.0` | Apache-2.0 (Kaldi legal notices) | see the project's LICENSE | <https://github.com/csukuangfj/kaldi-hmm-gmm> |
| kaldifst | `v1.9.2` | Apache-2.0 (Kaldi legal notices) | see the project's LICENSE | <https://github.com/k2-fsa/kaldifst> |
| OpenFst (sherpa-onnx fork) | `v1.8.5-2026-11-21` | Apache-2.0 | the OpenFst authors (see the project's AUTHORS) | <https://github.com/csukuangfj/openfst> |
| simple-sentencepiece | `v0.12` | Apache-2.0 | see the project's LICENSE | <https://github.com/pkufool/simple-sentencepiece> |
| darts-clone (`darts.h` in simple-sentencepiece) | `0.32` | BSD-2-Clause ([`LICENSES/darts-clone-BSD-2-Clause.txt`](LICENSES/darts-clone-BSD-2-Clause.txt)) | Copyright (c) 2008-2014, Susumu Yata | <https://github.com/s-yata/darts-clone> |
| libc++ `basic_filebuf`, modified (`basic-filebuf.h` in kaldifst and kaldi_native_io) | as in those projects | MIT or University of Illinois/NCSA ([`LICENSES/libcxx-basic-filebuf-MIT-NCSA.txt`](LICENSES/libcxx-basic-filebuf-MIT-NCSA.txt)) | Copyright (c) 2009-2014 by the contributors listed in CREDITS.TXT (included in the license file) | <https://libcxx.llvm.org/> |
| nlohmann/json | `v3.12.0` | MIT ([`LICENSES/nlohmann-json-MIT.txt`](LICENSES/nlohmann-json-MIT.txt)) | Copyright (c) 2013-2025 Niels Lohmann | <https://github.com/nlohmann/json> |
| utf8proc | `v2.12.0` | MIT and the Unicode data license ([`LICENSES/utf8proc-LICENSE.md`](LICENSES/utf8proc-LICENSE.md)) | Copyright © 2014-2021 Steven G. Johnson, Jiahao Chen, Tony Kelman, Jonas Fonseca and contributors; Copyright (c) 2009, 2013 Public Software Group e. V.; Copyright (c) 1991-2007 Unicode, Inc. | <https://github.com/JuliaStrings/utf8proc> |
| KISS FFT | commit `de93ec3` | BSD-3-Clause ([`LICENSES/kissfft-BSD-3-Clause.txt`](LICENSES/kissfft-BSD-3-Clause.txt)) | Copyright (c) 2003-2010 Mark Borgerding | <https://github.com/mborgerding/kissfft> |
| hclust-cpp (fastcluster) | `2026-02-25` | BSD-2-Clause ([`LICENSES/hclust-cpp-BSD-2-Clause.txt`](LICENSES/hclust-cpp-BSD-2-Clause.txt)) | © 2011 Daniel Müllner; © 2018 Christoph Dalitz | <https://github.com/csukuangfj/hclust-cpp> |
| Eigen | `5.0.1` | MPL-2.0 ([`LICENSES/MPL-2.0.txt`](LICENSES/MPL-2.0.txt)) | the Eigen authors | Source Code Form: <https://gitlab.com/libeigen/eigen/-/tree/5.0.1> |

espeak-ng's 2-clause-BSD `getopt.c` is compiled only on Windows and is not in
the APK.

### Android app (Java bytecode)

| Component | Version | License | Source |
|---|---|---|---|
| sherpa-onnx TTS engine app and Kotlin API | `v2.0.4` | Apache-2.0 | <https://github.com/k2-fsa/sherpa-onnx/tree/v2.0.4/android/SherpaOnnxTtsEngine> |
| AndroidX libraries (core 1.12.0, appcompat 1.6.1, Jetpack Compose ui 1.5.0, material3 1.1.1 and their dependencies) | as listed | Apache-2.0 | <https://developer.android.com/jetpack/androidx> |
| Material Components for Android | `1.9.0` | Apache-2.0 | <https://github.com/material-components/material-components-android> |
| Kotlin standard library and kotlinx.coroutines | Kotlin 1.9.0, coroutines 1.6.4 | Apache-2.0 | <https://github.com/JetBrains/kotlin>, <https://github.com/Kotlin/kotlinx.coroutines> |

### Model and data (APK assets)

| File | License | Source |
|---|---|---|
| `matcha-icefall-zh-en/model-steps-3.onnx` | Apache-2.0 (as stated on ModelScope) | <https://modelscope.cn/models/dengcunqin/matcha_tts_zh_en_20251010> |
| `matcha-icefall-zh-en/tokens.txt` | Apache-2.0; generated by sherpa-onnx `scripts/matcha-tts/zh-en/generate_tokens.py` from the model's `vocab_tts.txt` (ModelScope, Apache-2.0) | <https://github.com/k2-fsa/sherpa-onnx/tree/v2.0.4/scripts/matcha-tts/zh-en> |
| `vocos-16khz-univ.onnx` vocoder | Apache-2.0 (as stated on ModelScope; the same file, SHA-256 `b599142a1fb8ff03de3e…`, is in the model repository above). The Vocos architecture is from <https://github.com/charactr-platform/vocos> (MIT) | ModelScope repository above; also `vocoder-models/vocos-16khz-univ.onnx` in sherpa-onnx releases |
| `matcha-icefall-zh-en/phone-zh.fst`, `date-zh.fst`, `number-zh.fst` (Chinese number/date/phone rules) | Apache-2.0 | <https://huggingface.co/csukuangfj/icefall-tts-aishell3-vits-low-2024-04-06> (`data/phone.fst`, `date.fst`, `number.fst`) |
| `matcha-icefall-zh-en/lexicon.txt` | Apache-2.0 (sherpa-onnx); generated by `scripts/matcha-tts/zh-en/generate_lexicon.py` from the pinyin data of pypinyin, phrase-pinyin-data and pinyin-data (MIT, [`LICENSES/pypinyin-MIT.txt`](LICENSES/pypinyin-MIT.txt); Copyright (c) 2016-2017 mozillazg, 闲耘) | <https://github.com/k2-fsa/sherpa-onnx/tree/v2.0.4/scripts/matcha-tts/zh-en> |
| `matcha-icefall-zh-en/espeak-ng-data/` (7 English files) | GPL-3.0-or-later (part of espeak-ng) | built from espeak-ng commit `fe4ad0a` by `scripts/build-espeak-ng-data.sh` |

In int8 APKs, `model-steps-3.onnx` and `vocos-16khz-univ.onnx` are modified:
`scripts/quantize-int8.py` quantizes them to 8-bit weights with ONNX Runtime's
`quantize_dynamic` and records this in each file's `quantization` metadata
entry. The originals' Apache-2.0 license applies to these derived files.

The sherpa-onnx package `tts-models/matcha-icefall-zh-en.tar.bz2` combines
the model files above.

### Training data of the model

The author publishes the model under Apache-2.0, and its ModelScope card says
the weights are free for commercial use. The card also says the model was
fine-tuned from [matcha_tts_zh_en](https://modelscope.cn/models/dengcunqin/matcha_tts_zh_en).
That model's card says it was trained with the "baker tts" model of the
icefall examples, on mixed Chinese and English data. icefall's
[baker_zh recipe](https://github.com/k2-fsa/icefall/blob/master/egs/baker_zh/TTS/README.md)
uses the DataBaker Chinese speech dataset and states that the dataset is for
non-commercial use only. The cards do not say whether recordings from that
dataset were used, or which data the vocoder was trained on. Ask the model's
author before using the model commercially.

## What this means for an APK

An APK built with `espeak_oov` (or from a sherpa-onnx 1.x tag) contains
espeak-ng and is distributed under the GNU GPL v3.0 or later. Its
Corresponding Source is this repository at the commit named in the release
notes, plus the sherpa-onnx tag and espeak-ng commit named there; the other
components keep their own licenses listed above.
