// sherpa-onnx/csrc/espeak-oov.h
//
// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (c) 2026 sherman-yang (matcha-icefall-tts)
//
// espeak-ng fallback for English words that are not in the lexicon of the
// matcha-icefall-zh-en model. Added by the matcha-icefall-tts build patch
// (patches/espeak-oov); not part of upstream sherpa-onnx.

#ifndef SHERPA_ONNX_CSRC_ESPEAK_OOV_H_
#define SHERPA_ONNX_CSRC_ESPEAK_OOV_H_

#include <cstdint>
#include <string>
#include <vector>

namespace sherpa_onnx {

// Initializes espeak-ng once per process with the given espeak-ng-data
// directory (a real filesystem path). Returns true on success.
bool InitEspeakForOov(const std::string &data_dir);

// Phonemizes one English word with espeak-ng voice "en-us" and rewrites the
// IPA with the replacement table that sherpa-onnx < 2.0 applied for
// matcha-icefall-zh-en (upstream PR #2853). Returns an empty string if
// espeak-ng is not initialized or produced nothing.
std::u32string PhonemizeEnglishWordForMatchaZhEn(const std::string &word);

// Splits a sentence's token ids into pieces of at most max_len ids, breaking
// after the last space token (space_id) in each piece when there is one.
// The acoustic model fails on very long inputs (e.g. 1198 ids), which
// would abort the engine process.
std::vector<std::vector<int64_t>> SplitLongTokenSequence(
    const std::vector<int64_t> &ids, int64_t space_id, int32_t max_len);

}  // namespace sherpa_onnx

#endif  // SHERPA_ONNX_CSRC_ESPEAK_OOV_H_
