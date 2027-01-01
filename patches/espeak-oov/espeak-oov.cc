// sherpa-onnx/csrc/espeak-oov.cc
//
// SPDX-License-Identifier: GPL-3.0-or-later AND Apache-2.0
// InitEspeakForOov is adapted from InitEspeak in sherpa-onnx
// sherpa-onnx/csrc/piper-phonemize-lexicon.cc (Copyright (c) 2022-2023
// Xiaomi Corporation); Replacements/ApplyReplacements from kReplacements and
// ApplyReplacements in sherpa-onnx/csrc/matcha-tts-lexicon.cc (Copyright (c)
// 2025 Xiaomi Corporation); both at sherpa-onnx commit 1a9d234ab, Apache
// License 2.0 (LICENSES/Apache-2.0.txt). Modified by matcha-icefall-tts.
// Changes and the rest of the file: Copyright (c) 2026 sherman-yang (matcha-icefall-tts).
//
// Added by the matcha-icefall-tts build patch (patches/espeak-oov); not part
// of upstream sherpa-onnx. Calls the espeak-ng library: voice en-us, IPA
// output, clause by clause, as sherpa-onnx < 2.0 did (language-switch markers
// such as "(en)" removed, punctuation appended from the clause terminator).
// The output is not NFD-decomposed, so "ç" stays one codepoint, which is the
// token the model has.

#include "sherpa-onnx/csrc/espeak-oov.h"

#include <mutex>  // NOLINT
#include <string>
#include <utility>
#include <vector>

#include "espeak-ng/speak_lib.h"
#include "sherpa-onnx/csrc/macros.h"
#include "sherpa-onnx/csrc/text-utils.h"

namespace sherpa_onnx {

namespace {

// Clause terminators returned by espeak_TextToPhonemesWithTerminator; the
// values are those of src/libespeak-ng/translate.h, which is not installed.
constexpr int kClauseIntonationFullStop = 0x00000000;
constexpr int kClauseIntonationComma = 0x00001000;
constexpr int kClauseIntonationQuestion = 0x00002000;
constexpr int kClauseIntonationExclamation = 0x00003000;
constexpr int kClauseTypeClause = 0x00040000;
constexpr int kClauseTypeSentence = 0x00080000;

constexpr int kClausePeriod =
    40 | kClauseIntonationFullStop | kClauseTypeSentence;
constexpr int kClauseComma = 20 | kClauseIntonationComma | kClauseTypeClause;
constexpr int kClauseQuestion =
    40 | kClauseIntonationQuestion | kClauseTypeSentence;
constexpr int kClauseExclamation =
    45 | kClauseIntonationExclamation | kClauseTypeSentence;
constexpr int kClauseColon = 30 | kClauseIntonationFullStop | kClauseTypeClause;
constexpr int kClauseSemicolon =
    30 | kClauseIntonationComma | kClauseTypeClause;

// Same entries and order as kReplacements in sherpa-onnx < 2.0.
const std::vector<std::pair<std::string, std::string>> &Replacements() {
  static const std::vector<std::pair<std::string, std::string>> r = {
      {"ɝ", "ɜɹ"}, {"ɚ", "əɹ"}, {"eɪ", "A"}, {"aɪ", "I"}, {"ɔɪ", "Y"},
      {"oʊ", "O"},  {"əʊ", "O"},  {"aʊ", "W"}, {"tʃ", "ʧ"}, {"dʒ", "ʤ"},
      {"ː", ""},    {"g", "ɡ"},   {"r", "ɹ"},  {"e", "ɛ"},
  };
  return r;
}

std::string ApplyReplacements(std::string s) {
  for (const auto &p : Replacements()) {
    const std::string &from = p.first;
    const std::string &to = p.second;
    size_t pos = 0;
    while ((pos = s.find(from, pos)) != std::string::npos) {
      s.replace(pos, from.size(), to);
      pos += to.size();
    }
  }
  return s;
}

std::mutex &EspeakMutex() {
  static std::mutex m;
  return m;
}

bool &EspeakReady() {
  static bool ready = false;
  return ready;
}

// IPA for `text`, clause by clause, with "(lang)" markers removed and the
// clause punctuation appended.
std::u32string PhonemizeEnUs(const std::string &text) {
  std::u32string out;
  if (espeak_SetVoiceByName("en-us") != EE_OK) {
    SHERPA_ONNX_LOGE("espeak-oov: failed to set espeak-ng voice en-us");
    return out;
  }

  std::string copy(text);  // espeak-ng advances the pointer through it
  const char *p = copy.c_str();
  int terminator = 0;
  while (p != nullptr) {
    const char *phonemes = espeak_TextToPhonemesWithTerminator(
        reinterpret_cast<const void **>(&p), espeakCHARS_AUTO,
        espeakPHONEMES_IPA, &terminator);
    bool in_language_flag = false;
    for (char32_t c : Utf8ToUtf32(phonemes ? phonemes : "")) {
      if (in_language_flag) {
        if (c == U')') in_language_flag = false;
      } else if (c == U'(') {
        in_language_flag = true;
      } else {
        out.push_back(c);
      }
    }

    int punctuation = terminator & 0x000FFFFF;
    if (punctuation == kClausePeriod) {
      out.push_back(U'.');
    } else if (punctuation == kClauseQuestion) {
      out.push_back(U'?');
    } else if (punctuation == kClauseExclamation) {
      out.push_back(U'!');
    } else if (punctuation == kClauseComma) {
      out += U", ";
    } else if (punctuation == kClauseColon) {
      out += U": ";
    } else if (punctuation == kClauseSemicolon) {
      out += U"; ";
    }
  }
  return out;
}

}  // namespace

bool InitEspeakForOov(const std::string &data_dir) {
  static std::once_flag init_flag;
  std::call_once(init_flag, [&data_dir]() {
    if (data_dir.empty() || data_dir[0] != '/') {
      SHERPA_ONNX_LOGE(
          "espeak-oov: data dir must be an absolute filesystem path, got "
          "'%s'. English words missing from the lexicon will be skipped.",
          data_dir.c_str());
      return;
    }
    // Without DONT_EXIT, espeak-ng ends the process if its data is missing or
    // damaged; with it, the result is then 0.
    int32_t result =
        espeak_Initialize(AUDIO_OUTPUT_SYNCHRONOUS, 0, data_dir.c_str(),
                          espeakINITIALIZE_DONT_EXIT);
    if (result != 22050) {
      SHERPA_ONNX_LOGE(
          "espeak-oov: failed to initialize espeak-ng with data dir '%s' "
          "(return code %d). English words missing from the lexicon will be "
          "skipped.",
          data_dir.c_str(), result);
      return;
    }
    EspeakReady() = true;
  });
  return EspeakReady();
}

std::u32string PhonemizeEnglishWordForMatchaZhEn(const std::string &word) {
  if (!EspeakReady()) {
    return {};
  }

  std::u32string phonemes;
  {
    std::lock_guard<std::mutex> lock(EspeakMutex());
    phonemes = PhonemizeEnUs(word);
  }

  return Utf8ToUtf32(ApplyReplacements(Utf32ToUtf8(phonemes)));
}

std::vector<std::vector<int64_t>> SplitLongTokenSequence(
    const std::vector<int64_t> &ids, int64_t space_id, int32_t max_len) {
  std::vector<std::vector<int64_t>> pieces;
  size_t n = ids.size();
  size_t limit = static_cast<size_t>(max_len > 0 ? max_len : 1);
  size_t start = 0;
  while (n - start > limit) {
    size_t end = start + limit;
    for (size_t k = end; k > start + limit / 2; --k) {
      if (ids[k - 1] == space_id) {
        end = k;
        break;
      }
    }
    pieces.emplace_back(ids.begin() + start, ids.begin() + end);
    start = end;
  }
  pieces.emplace_back(ids.begin() + start, ids.end());
  return pieces;
}

}  // namespace sherpa_onnx
