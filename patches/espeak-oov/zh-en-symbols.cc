// sherpa-onnx/csrc/zh-en-symbols.cc
//
// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (c) 2026 sherman-yang (matcha-icefall-tts)
//
// Added by the matcha-icefall-tts build patch (patches/espeak-oov); not part
// of upstream sherpa-onnx. See zh-en-symbols.h for the rules.

#include "sherpa-onnx/csrc/zh-en-symbols.h"

#include <cctype>
#include <regex>  // NOLINT
#include <string>

#include "sherpa-onnx/csrc/text-utils.h"

namespace sherpa_onnx {

namespace {

bool IsEmojiLike(char32_t c) {
  return (c >= 0x1F000 && c <= 0x1FAFF) ||  // emoji, pictographs, flags
         (c >= 0x2600 && c <= 0x27BF) ||    // misc symbols, dingbats (★ ✓)
         (c >= 0x2B00 && c <= 0x2BFF) ||    // misc symbols and arrows (⭐)
         (c >= 0xE0020 && c <= 0xE007F) ||  // emoji tag sequences
         c == 0xFE0E || c == 0xFE0F ||      // variation selectors
         c == 0x200D || c == 0x20E3;        // ZWJ, keycap
}

std::string RemoveEmoji(const std::string &text) {
  std::u32string in = Utf8ToUtf32(text);
  std::u32string out;
  out.reserve(in.size());
  for (char32_t c : in) {
    if (!IsEmojiLike(c)) out.push_back(c);
  }
  return Utf32ToUtf8(out);
}

// A part of an address that is read letter by letter: one or two letters
// (a, b, io, cn, ca, uk, ai), plus the three-letter exception "edu" (said
// "E-D-U" in English). Other longer parts are read as words (com, net, org,
// gov, john).
std::string ReadAddressPart(const std::string &part) {
  bool letters = !part.empty();
  for (char c : part) {
    if (!std::isalpha(static_cast<unsigned char>(c))) letters = false;
  }
  std::string lower;
  for (char c : part) {
    lower.push_back(static_cast<char>(std::tolower(static_cast<unsigned char>(c))));
  }
  if (!letters || (part.size() > 2 && lower != "edu")) return part;
  std::string out;
  for (char c : part) {
    if (!out.empty()) out.push_back(' ');
    out.push_back(static_cast<char>(std::toupper(static_cast<unsigned char>(c))));
  }
  return out;
}

// Reads an e-mail address or URL as English words, one space between words:
// a@b.com -> "A at B dot com", x.io/a_b -> "X dot I O slash A underscore B".
std::string SpellAddress(const std::string &s) {
  std::string out;
  std::string part;
  auto emit = [&out](const std::string &word) {
    if (word.empty()) return;
    if (!out.empty()) out.push_back(' ');
    out += word;
  };
  for (char c : s) {
    if (std::isalnum(static_cast<unsigned char>(c))) {
      part.push_back(c);
      continue;
    }
    emit(ReadAddressPart(part));
    part.clear();
    switch (c) {
      case '@': emit("at"); break;
      case '.': emit("dot"); break;
      case '/': emit("slash"); break;
      case '_': emit("underscore"); break;
      case '-': emit("dash"); break;
      case '+': emit("plus"); break;
      case ':': emit("colon"); break;
      default: break;  // other punctuation is not read
    }
  }
  emit(ReadAddressPart(part));
  return out;
}

// Collapses runs of spaces into one and removes spaces next to Chinese or
// sentence punctuation, so replacements do not add pauses.
std::string TidySpaces(const std::string &text) {
  static const std::regex kRuns(R"( {2,})");
  static const std::regex kBeforePunct(
      R"( +(,|\.|!|\?|;|:|，|。|！|？|；|：|、))");
  static const std::regex kAfterPunct(R"((，|。|！|？|；|：|、) +)");
  std::string s = std::regex_replace(text, kRuns, " ");
  s = std::regex_replace(s, kBeforePunct, "$1");
  s = std::regex_replace(s, kAfterPunct, "$1");
  return s;
}

template <typename F>
std::string ReplaceEach(const std::string &text, const std::regex &re, F f) {
  std::string out;
  auto begin = std::sregex_iterator(text.begin(), text.end(), re);
  auto end = std::sregex_iterator();
  size_t last = 0;
  for (auto it = begin; it != end; ++it) {
    out.append(text, last, it->position() - last);
    out += " " + f(*it) + " ";  // spaces tidied by TidySpaces()
    last = it->position() + it->length();
  }
  out.append(text, last, std::string::npos);
  return out;
}

}  // namespace

std::string NormalizeSymbolsZhEn(const std::string &text) {
  // The patterns below only use ASCII character classes; multi-byte symbols
  // appear as literal alternatives, so matching byte-wise on UTF-8 is safe.
  static const std::regex kEmail(
      R"([A-Za-z0-9._%+-]+@[A-Za-z0-9-]+(\.[A-Za-z0-9-]+)+)");
  static const std::regex kUrl(
      R"(((https?://)|(www\.))[A-Za-z0-9._~:/?#@!$&'*+,;=%-]+)");
  static const std::regex kScheme(R"(^https?://)");
  static const std::regex kYuanNumber(R"((¥|￥)\s*([0-9]+(\.[0-9]+)?))");
  static const std::regex kYuan(R"(¥|￥)");
  static const std::regex kPercent(R"(([0-9]+(\.[0-9]+)?)\s*(%|％))");
  static const std::regex kCelsius(R"(℃)");
  static const std::regex kFahrenheit(R"(℉)");

  std::string s = RemoveEmoji(text);

  s = ReplaceEach(s, kEmail,
                  [](const std::smatch &m) { return SpellAddress(m.str()); });

  s = ReplaceEach(s, kUrl, [](const std::smatch &m) {
    std::string url = std::regex_replace(m.str(), kScheme, "");
    std::string trailing;  // sentence punctuation right after the URL
    while (!url.empty() &&
           std::string(".,;:!?").find(url.back()) != std::string::npos) {
      trailing.insert(trailing.begin(), url.back());
      url.pop_back();
    }
    return SpellAddress(url) + trailing;
  });

  s = std::regex_replace(s, kYuanNumber, "$2元");
  s = std::regex_replace(s, kYuan, "元");
  s = std::regex_replace(s, kPercent, "百分之$1");
  s = std::regex_replace(s, kCelsius, "摄氏度");
  s = std::regex_replace(s, kFahrenheit, "华氏度");

  return TidySpaces(s);
}

}  // namespace sherpa_onnx
