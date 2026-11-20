// sherpa-onnx/csrc/espeak-oov.cc
//
// Added by the matcha-icefall-tts build patch (patches/espeak-oov); not part
// of upstream sherpa-onnx. The espeak-ng calls follow sherpa-onnx < 2.0
// (piper-phonemize-lexicon.cc and matcha-tts-lexicon.cc).

#include "sherpa-onnx/csrc/espeak-oov.h"

#include <exception>
#include <mutex>  // NOLINT
#include <string>
#include <utility>
#include <vector>

#include "espeak-ng/speak_lib.h"
#include "phonemize.hpp"  // NOLINT
#include "sherpa-onnx/csrc/macros.h"
#include "sherpa-onnx/csrc/text-utils.h"

namespace sherpa_onnx {

namespace {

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
    int32_t result =
        espeak_Initialize(AUDIO_OUTPUT_SYNCHRONOUS, 0, data_dir.c_str(), 0);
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

  std::vector<std::vector<piper::Phoneme>> phonemes;
  {
    std::lock_guard<std::mutex> lock(EspeakMutex());
    piper::eSpeakPhonemeConfig config;
    config.voice = "en-us";
    try {
      piper::phonemize_eSpeak(word, config, phonemes);
    } catch (const std::exception &ex) {
      SHERPA_ONNX_LOGE("espeak-oov: failed to phonemize '%s': %s",
                       word.c_str(), ex.what());
      return {};
    }
  }

  std::u32string joined;
  for (const auto &sentence : phonemes) {
    for (piper::Phoneme p : sentence) {
      joined.push_back(static_cast<char32_t>(p));
    }
  }

  return Utf8ToUtf32(ApplyReplacements(Utf32ToUtf8(joined)));
}

}  // namespace sherpa_onnx
