// sherpa-onnx/csrc/zh-en-symbols.cc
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

// Spells punctuation inside an e-mail address or URL as English words.
std::string SpellAddress(const std::string &s) {
  std::string out;
  for (char c : s) {
    switch (c) {
      case '@': out += " at "; break;
      case '.': out += " dot "; break;
      case '/': out += " slash "; break;
      case '_': out += " underscore "; break;
      case '-': out += " dash "; break;
      case '+': out += " plus "; break;
      case ':': out += " colon "; break;
      default:
        if (std::isalnum(static_cast<unsigned char>(c))) {
          out.push_back(c);
        } else {
          out.push_back(' ');
        }
    }
  }
  return out;
}

template <typename F>
std::string ReplaceEach(const std::string &text, const std::regex &re, F f) {
  std::string out;
  auto begin = std::sregex_iterator(text.begin(), text.end(), re);
  auto end = std::sregex_iterator();
  size_t last = 0;
  for (auto it = begin; it != end; ++it) {
    out.append(text, last, it->position() - last);
    out += " " + f(*it) + " ";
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

  return s;
}

}  // namespace sherpa_onnx
