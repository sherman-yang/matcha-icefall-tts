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

#include "sherpa-onnx/csrc/macros.h"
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

// Zero-width and other invisible format characters, such as the padding
// that e-mails put after their preview line, soft hyphens and direction marks.
bool IsInvisible(char32_t c) {
  return c == 0x00AD || c == 0x034F || c == 0x061C || c == 0x115F ||
         c == 0x1160 || c == 0x17B4 || c == 0x17B5 ||
         (c >= 0x180B && c <= 0x180F) || (c >= 0x200B && c <= 0x200F) ||
         (c >= 0x202A && c <= 0x202E) || (c >= 0x2060 && c <= 0x206F) ||
         c == 0x3164 || c == 0xFEFF || c == 0xFFA0;
}

bool IsSpecialSpace(char32_t c) {
  return c == 0x00A0 || (c >= 0x2000 && c <= 0x200A) || c == 0x202F ||
         c == 0x205F || c == 0x3000;
}

std::string RemoveInvisibleAndEmoji(const std::string &text) {
  std::u32string in = Utf8ToUtf32(text);
  std::u32string out;
  out.reserve(in.size());
  for (char32_t c : in) {
    if (IsSpecialSpace(c)) {
      out.push_back(U' ');
    } else if (!IsInvisible(c) && !IsEmojiLike(c)) {
      out.push_back(c);
    }
  }
  return Utf32ToUtf8(out);
}

// Replaces each match of `re` by f(match), with `pad` on both sides.
template <typename F>
std::string ReplaceEach(const std::string &text, const std::regex &re,
                        const std::string &pad, F f) {
  std::string out;
  auto begin = std::sregex_iterator(text.begin(), text.end(), re);
  auto end = std::sregex_iterator();
  size_t last = 0;
  for (auto it = begin; it != end; ++it) {
    out.append(text, last, it->position() - last);
    out += pad + f(*it) + pad;
    last = it->position() + it->length();
  }
  out.append(text, last, std::string::npos);
  return out;
}

// Longest run of characters that the e-mail and percent rules look at. Their
// time grows with the square of a run's length. An e-mail address has at most
// 254 characters.
constexpr size_t kMaxRunBytes = 256;

// ReplaceEach(), but leaves every run of more than kMaxRunBytes characters for
// which in_run() is true as it is. in_run() must be true for each character
// that a match can start with.
template <typename InRun, typename F>
std::string ReplaceOutsideLongRuns(const std::string &text,
                                   const std::regex &re, const std::string &pad,
                                   InRun in_run, F f) {
  std::string out;
  size_t done = 0;
  size_t i = 0;
  while (i < text.size()) {
    size_t start = i;
    while (i < text.size() && in_run(text[i])) ++i;
    if (i - start > kMaxRunBytes) {
      out += ReplaceEach(text.substr(done, start - done), re, pad, f);
      out.append(text, start, i - start);
      done = i;
    }
    if (i == start) ++i;
  }
  return out + ReplaceEach(text.substr(done), re, pad, f);
}

bool IsAsciiDigit(char c) { return c >= '0' && c <= '9'; }

bool IsAsciiAlnum(char c) {
  return IsAsciiDigit(c) || (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z');
}

// Removes the markers of **bold** and __bold__. Keeps ** between two digits
// (2**3**2), and __ next to a letter or digit (foo__bar__baz) or inside a web
// address (https://x.io/__init__.py).
std::string StripBold(const std::string &line) {
  static const std::regex kStars(R"(\*\*([^*]+)\*\*)");
  static const std::regex kUnderscores(R"(__([^_]+)__)");

  auto before = [](const std::string &s, const std::smatch &m) {
    return m.position() > 0 ? s[m.position() - 1] : ' ';
  };
  auto after = [](const std::string &s, const std::smatch &m) {
    size_t end = m.position() + m.length();
    return end < s.size() ? s[end] : ' ';
  };

  std::string s = ReplaceEach(line, kStars, "", [&](const std::smatch &m) {
    bool keep = IsAsciiDigit(before(line, m)) && IsAsciiDigit(after(line, m));
    return keep ? m.str() : m.str(1);
  });
  return ReplaceEach(s, kUnderscores, "", [&](const std::smatch &m) {
    size_t start = m.position();
    while (start > 0 && s[start - 1] != ' ' && s[start - 1] != '\t') --start;
    std::string word = s.substr(start, m.position() - start);
    bool keep = IsAsciiAlnum(before(s, m)) || IsAsciiAlnum(after(s, m)) ||
                word.find("://") != std::string::npos ||
                word.find("www.") != std::string::npos;
    return keep ? m.str() : m.str(1);
  });
}

// Inline Markdown rules take time quadratic in the line length on some
// inputs (e.g. many unclosed "![](" in one line: 1.3 s for 10 KB), so they
// only run on lines up to this many bytes; longer lines keep inline markup.
constexpr size_t kMaxInlineMarkdownBytes = 4096;

// Removes the Markdown markup of one line, keeping the text it marks up.
std::string StripMarkdownLine(const std::string &line) {
  static const std::regex kFence(R"(^\s*(```|~~~)[A-Za-z0-9_+-]*\s*$)");
  static const std::regex kRule(R"(^\s*([-*_])(\s*\1){2,}\s*$)");
  // No two \s* next to each other: on a long run of blanks they take time
  // quadratic in its length, and libc++ (Android) then throws.
  static const std::regex kTableRule(
      R"(^\s*(\|\s*)?(:?-+:?\s*\|\s*)+(:?-+:?\s*)?$)");
  static const std::regex kLineStart(R"(^\s*((>\s*)+|#{1,6}\s+|[-*+]\s+)+)");
  static const std::regex kImage(R"(!\[([^\]]*)\]\([^)]*\))");
  static const std::regex kLink(R"(\[([^\]]+)\]\([^)]*\))");
  static const std::regex kItalic(
      R"((^|[^A-Za-z0-9*])\*([^*\s]([^*]*[^*\s])?)\*)");
  static const std::regex kStrike(R"(~~([^~]+)~~)");
  static const std::regex kCode(R"(`+([^`]+)`+)");

  if (std::regex_match(line, kFence) || std::regex_match(line, kRule) ||
      std::regex_match(line, kTableRule)) {
    return "";
  }
  std::string s = std::regex_replace(line, kLineStart, "");
  size_t first = s.find_first_not_of(" \t");
  if (first != std::string::npos && s[first] == '|') {  // table row
    size_t last = s.find_last_not_of(" \t\r");
    s = s.substr(first + 1, last - first - (s[last] == '|' ? 1 : 0));
    std::string row;
    for (char c : s) {
      if (c == '|') {
        row += " , ";
      } else {
        row.push_back(c);
      }
    }
    s = row;
  }
  if (s.size() > kMaxInlineMarkdownBytes) return s;
  s = std::regex_replace(s, kImage, "$1");
  s = std::regex_replace(s, kLink, "$1");
  s = StripBold(s);
  s = std::regex_replace(s, kItalic, "$1$2");
  s = std::regex_replace(s, kStrike, "$1");
  return std::regex_replace(s, kCode, "$1");
}

std::string StripMarkdown(const std::string &text) {
  std::string out;
  size_t start = 0;
  while (true) {
    size_t end = text.find('\n', start);
    out += StripMarkdownLine(text.substr(start, end - start));
    if (end == std::string::npos) break;
    out.push_back('\n');
    start = end + 1;
  }
  return out;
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

// "1,299" -> "1299"
std::string RemoveCommas(const std::string &number) {
  std::string out;
  for (char c : number) {
    if (c != ',') out.push_back(c);
  }
  return out;
}

// One space for each run of spaces and tabs, so that the \s* of the rules
// below never scan a long run again from each of its characters.
std::string CollapseBlanks(const std::string &text) {
  std::string out;
  for (char c : text) {
    if (c != ' ' && c != '\t') {
      out.push_back(c);
    } else if (out.empty() || out.back() != ' ') {
      out.push_back(' ');
    }
  }
  return out;
}

std::string ApplySymbolRules(const std::string &text) {
  // The patterns below only use ASCII character classes; multi-byte symbols
  // appear as literal alternatives, so matching byte-wise on UTF-8 is safe.
  static const std::regex kEmail(
      R"([A-Za-z0-9._%+-]+@[A-Za-z0-9-]+(\.[A-Za-z0-9-]+)+)");
  static const std::regex kUrl(
      R"(((https?://)|(www\.))[A-Za-z0-9._~:/?#@!$&'*+,;=%-]+)");
  static const std::regex kScheme(R"(^https?://)");
  // Group 2: the number, with or without thousands commas. Group 6: 万, 亿.
  static const std::regex kYuanNumber(
      R"((¥|￥)\s*(([0-9]{1,3}(,[0-9]{3})+(?![0-9])|[0-9]+)(\.[0-9]+)?))"
      R"((?:\s*(万亿|万|亿))?(?:元)?)");
  static const std::regex kYuan(R"(¥|￥)");
  static const std::regex kPercentRange(
      R"(([0-9]+(?:,[0-9]{3})*(?:\.[0-9]+)?)\s*(?:%|％)\s*-\s*([0-9]+(?:,[0-9]{3})*(?:\.[0-9]+)?)\s*(?:%|％))");
  static const std::regex kPercent(
      R"((([0-9]{1,3}(,[0-9]{3})+|[0-9]+)(\.[0-9]+)?)\s*(%|％))");
  // " ?" and not \s*: CollapseBlanks() leaves one space at most, and \s*
  // would scan a long run of line breaks again from each of them.
  static const std::regex kCelsius(R"( ?(℃|° ?C(?![A-Za-z])))");
  static const std::regex kFahrenheit(R"( ?(℉|° ?F(?![A-Za-z])))");
  static const std::regex kDegree(R"( ?°)");

  std::string s =
      CollapseBlanks(StripMarkdown(RemoveInvisibleAndEmoji(text)));

  // The spaces around an address are tidied by TidySpaces().
  s = ReplaceOutsideLongRuns(
      s, kEmail, " ",
      [](char c) {
        return IsAsciiAlnum(c) || c == '.' || c == '_' || c == '%' ||
               c == '+' || c == '-' || c == '@';
      },
      [](const std::smatch &m) { return SpellAddress(m.str()); });

  s = ReplaceEach(s, kUrl, " ", [](const std::smatch &m) {
    std::string url = std::regex_replace(m.str(), kScheme, "");
    std::string trailing;  // sentence punctuation right after the URL
    while (!url.empty() &&
           std::string(".,;:!?").find(url.back()) != std::string::npos) {
      trailing.insert(trailing.begin(), url.back());
      url.pop_back();
    }
    return SpellAddress(url) + trailing;
  });

  s = ReplaceEach(s, kYuanNumber, "", [](const std::smatch &m) {
    return RemoveCommas(m.str(2)) + m.str(6) + "元";
  });
  s = std::regex_replace(s, kYuan, "元");
  auto in_number = [](char c) { return IsAsciiDigit(c) || c == ',' || c == '.'; };
  s = ReplaceOutsideLongRuns(s, kPercentRange, "", in_number, [](const std::smatch &m) {
    return "百分之" + RemoveCommas(m.str(1)) + "到百分之" + RemoveCommas(m.str(2));
  });
  s = ReplaceOutsideLongRuns(s, kPercent, "", in_number,
      [](const std::smatch &m) { return "百分之" + RemoveCommas(m.str(1)); });
  s = std::regex_replace(s, kCelsius, "度");
  s = std::regex_replace(s, kFahrenheit, "华氏度");
  s = std::regex_replace(s, kDegree, "度");

  return TidySpaces(s);
}

}  // namespace

std::string NormalizeSymbolsZhEn(const std::string &text) {
  // libc++ throws when a match takes too many steps, and an exception would
  // end the engine's process.
  try {
    return ApplySymbolRules(text);
  } catch (const std::regex_error &e) {
    SHERPA_ONNX_LOGE("zh-en-symbols: %s; reading the text without symbol rules",
                     e.what());
    return text;
  }
}

}  // namespace sherpa_onnx
