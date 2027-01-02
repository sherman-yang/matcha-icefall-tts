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
#include <vector>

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

// True if the word that position `pos` of `s` is in starts a web address
// before `pos`.
bool InWebAddress(const std::string &s, size_t pos) {
  size_t start = pos;
  while (start > 0 && s[start - 1] != ' ' && s[start - 1] != '\t') --start;
  std::string word = s.substr(start, pos - start);
  return word.find("://") != std::string::npos ||
         word.find("www.") != std::string::npos;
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
    bool keep = IsAsciiAlnum(before(s, m)) || IsAsciiAlnum(after(s, m)) ||
                InWebAddress(s, m.position());
    return keep ? m.str() : m.str(1);
  });
}

// Removes the markers of _italic_. Keeps snake_case, paths (a/_b_/c) and web
// addresses.
std::string StripUnderscoreItalic(const std::string &line) {
  static const std::regex kItalic(
      R"((^|[^A-Za-z0-9_/])_([^_\s]([^_]*[^_\s])?)_(?![A-Za-z0-9_/]))");
  return ReplaceEach(line, kItalic, "", [&](const std::smatch &m) {
    bool keep = InWebAddress(line, m.position(2) - 1);
    return keep ? m.str() : m.str(1) + m.str(2);
  });
}

// Removes HTML tags that Markdown texts use, so a <br> is a pause. Other text
// in angle brackets, such as List<String>, is left alone.
std::string StripHtml(const std::string &line) {
  static const std::regex kAddress(R"(<(https?://[^\s<>]+)>)");
  static const std::regex kBreak(R"(<br\s*/?>)");
  static const std::regex kBlock(
      R"(</?(blockquote|center|dd|details|div|dl|dt|h[1-6]|hr|li|ol|p|pre|)"
      R"(summary|table|tbody|td|th|thead|tr|ul)(\s[^<>]*)?/?>)");
  static const std::regex kInline(
      R"(</?(a|abbr|b|code|del|em|font|i|img|ins|kbd|mark|picture|q|s|small|)"
      R"(source|span|strong|sub|sup|u)(\s[^<>]*)?/?>)");
  std::string s = std::regex_replace(line, kAddress, "$1");
  s = std::regex_replace(s, kBreak, ", ");
  s = std::regex_replace(s, kBlock, " ");
  return std::regex_replace(s, kInline, "");
}

bool EndsWith(const std::string &s, const std::string &end) {
  return s.size() >= end.size() &&
         s.compare(s.size() - end.size(), end.size(), end) == 0;
}

// Ends the line with a full stop, unless it is blank or already ends with
// punctuation, also before a closing quote or bracket.
void AddPause(std::string *line) {
  static const std::vector<std::string> kClosers = {
      "\"", "'", ")", "]", "”", "’", "）", "】", "》", "」", "』"};
  static const std::vector<std::string> kStops = {
      ".", ",", "!", "?", ";", ":", "。", "，", "！", "？", "；",
      "：", "、", "…", "—"};
  size_t last = line->find_last_not_of(" \t\r");
  if (last == std::string::npos) return;
  line->resize(last + 1);
  std::string s = *line;
  for (bool again = true; again;) {
    again = false;
    for (const auto &closer : kClosers) {
      if (EndsWith(s, closer)) {
        s.resize(s.size() - closer.size());
        again = true;
      }
    }
  }
  for (const auto &stop : kStops) {
    if (EndsWith(s, stop)) return;
  }
  *line += "。";
}

// A line that opens or closes a code block: ``` or ~~~, maybe with a language.
struct Fence {
  char marker = 0;  // 0: the line is not a fence
  size_t length = 0;
  std::string language;  // in lower case
};

Fence ParseFence(const std::string &line) {
  Fence fence;
  size_t i = line.find_first_not_of(" \t");
  if (i == std::string::npos || (line[i] != '`' && line[i] != '~')) return {};
  fence.marker = line[i];
  while (i < line.size() && line[i] == fence.marker) {
    ++i;
    ++fence.length;
  }
  if (fence.length < 3) return {};
  if (line.find(fence.marker, i) != std::string::npos) return {};
  i = line.find_first_not_of(" \t\r", i);
  if (i == std::string::npos) return fence;
  for (; i < line.size(); ++i) {
    char c = line[i];
    if (c == ' ' || c == '\t' || c == '\r') break;
    if (!IsAsciiAlnum(c) && c != '_' && c != '+' && c != '#' && c != '.' &&
        c != '-') {
      return {};
    }
    fence.language.push_back(
        static_cast<char>(std::tolower(static_cast<unsigned char>(c))));
  }
  return fence;
}

// If a block of program code opens at line i, the line that closes it;
// otherwise 0. Apps may send a text in pieces, so a block only counts if its
// opening line names a language, which no closing line does, and its closing
// line is there too. Blocks of plain text are read.
size_t CodeBlockEnd(const std::vector<Fence> &fences, size_t i) {
  const Fence &open = fences[i];
  const std::string &language = open.language;
  if (open.marker == 0 || language.empty() || language == "text" ||
      language == "txt" || language == "plain" || language == "plaintext" ||
      language == "markdown" || language == "md") {
    return 0;
  }
  for (size_t k = i + 1; k < fences.size(); ++k) {
    if (fences[k].marker == open.marker && fences[k].length >= open.length) {
      return fences[k].language.empty() ? k : 0;
    }
  }
  return 0;
}

enum class LineKind { kBlank, kHeading, kItem, kRow, kRule, kText };

LineKind KindOf(const std::string &line) {
  size_t i = line.find_first_not_of(" \t\r>");
  if (i == std::string::npos) return LineKind::kBlank;
  auto blank_at = [&line](size_t k) {
    return k < line.size() && (line[k] == ' ' || line[k] == '\t');
  };
  char c = line[i];
  if (c == '|') return LineKind::kRow;
  if (c == '#') {
    size_t k = i;
    while (k < line.size() && line[k] == '#') ++k;
    return k - i <= 6 && blank_at(k) ? LineKind::kHeading : LineKind::kText;
  }
  if (c == '-' || c == '*' || c == '+' || c == '_') {
    if (line.find_first_not_of(std::string(" \t\r") + c, i) ==
            std::string::npos &&
        line.size() - i >= 3) {
      return LineKind::kRule;
    }
    return c != '_' && blank_at(i + 1) ? LineKind::kItem : LineKind::kText;
  }
  size_t k = i;
  while (k < line.size() && k - i < 9 && IsAsciiDigit(line[k])) ++k;
  bool numbered = k > i && k < line.size() &&
                  (line[k] == '.' || line[k] == ')') && blank_at(k + 1);
  return numbered ? LineKind::kItem : LineKind::kText;
}

// Inline Markdown rules take time quadratic in the line length on some
// inputs (e.g. many unclosed "![](" in one line: 1.3 s for 10 KB), so they
// only run on lines up to this many bytes; longer lines keep inline markup.
constexpr size_t kMaxInlineMarkdownBytes = 4096;

// Removes the Markdown markup of one line, keeping the text it marks up.
std::string StripMarkdownLine(const std::string &line) {
  static const std::regex kRule(R"(^\s*([-*_])(\s*\1){2,}\s*$)");
  // No two \s* next to each other: on a long run of blanks they take time
  // quadratic in its length, and libc++ (Android) then throws.
  static const std::regex kTableRule(
      R"(^\s*(\|\s*)?(:?-+:?\s*\|\s*)+(:?-+:?\s*)?$)");
  static const std::regex kLineStart(R"(^\s*((>\s*)+|#{1,6}\s+|[-*+]\s+)+)");
  // The box of a task: - [ ] or 1. [x]
  static const std::regex kTask(
      R"(^(\s*(?:>\s*)*(?:[-*+]|[0-9]{1,9}[.)])\s+)\[[ xX]\]\s+)");
  static const std::regex kNote(R"(\[\^[A-Za-z]{0,8}-?[0-9]{1,3}\]:?)");
  // The first two also take an address with a pair of brackets in it.
  static const std::regex kImagePair(
      R"(!\[([^\]]*)\]\([^()]*\([^()]*\)[^()]*\))");
  static const std::regex kLinkPair(
      R"(\[([^\]]+)\]\([^()]*\([^()]*\)[^()]*\))");
  static const std::regex kImage(R"(!\[([^\]]*)\]\([^)]*\))");
  static const std::regex kLink(R"(\[([^\]]+)\]\([^)]*\))");
  static const std::regex kItalic(
      R"((^|[^A-Za-z0-9*])\*([^*\s]([^*]*[^*\s])?)\*)");
  static const std::regex kStrike(R"(~~([^~]+)~~)");
  static const std::regex kCode(R"(`+([^`]+)`+)");

  if (ParseFence(line).marker != 0 || std::regex_match(line, kRule) ||
      std::regex_match(line, kTableRule)) {
    return "";
  }
  std::string s = std::regex_replace(line, kTask, "$1");
  s = std::regex_replace(s, kLineStart, "");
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
  s = StripHtml(s);
  s = std::regex_replace(s, kNote, "");
  s = std::regex_replace(s, kImagePair, "$1");
  s = std::regex_replace(s, kLinkPair, "$1");
  s = std::regex_replace(s, kImage, "$1");
  s = std::regex_replace(s, kLink, "$1");
  s = StripBold(s);
  s = std::regex_replace(s, kItalic, "$1$2");
  s = StripUnderscoreItalic(s);
  s = StripBold(s);  // bold with italic text in it
  s = std::regex_replace(s, kStrike, "$1");
  return std::regex_replace(s, kCode, "$1");
}

// Removes Markdown markup, says "Code omitted" for each block of program code, and ends
// headings, list items and table rows with a pause.
std::string StripMarkdown(const std::string &text) {
  std::vector<std::string> lines;
  std::vector<Fence> fences;
  size_t start = 0;
  while (true) {
    size_t end = text.find('\n', start);
    lines.push_back(text.substr(start, end - start));
    fences.push_back(ParseFence(lines.back()));
    if (end == std::string::npos) break;
    start = end + 1;
  }

  std::vector<std::string> out;
  size_t last_text = 0;  // 1 + the index in `out` of the last line with text
  bool in_item = false;  // in a list item, which may go on over more lines
  for (size_t i = 0; i < lines.size(); ++i) {
    if (size_t end = CodeBlockEnd(fences, i)) {
      if (last_text > 0) AddPause(&out[last_text - 1]);
      out.push_back("Code omitted.");
      last_text = out.size();
      in_item = false;
      i = end;
      continue;
    }
    LineKind kind =
        fences[i].marker != 0 ? LineKind::kRule : KindOf(lines[i]);
    in_item = kind == LineKind::kItem || (in_item && kind == LineKind::kText);
    std::string s = StripMarkdownLine(lines[i]);
    if (i + 1 < lines.size()) {
      bool item_ends = in_item && (fences[i + 1].marker != 0 ||
                                   KindOf(lines[i + 1]) != LineKind::kText);
      if (kind == LineKind::kHeading || kind == LineKind::kRow || item_ends) {
        AddPause(&s);
      }
    }
    if (s.find_first_not_of(" \t\r") != std::string::npos) {
      last_text = out.size() + 1;
    }
    out.push_back(s);
  }

  std::string joined = out[0];
  for (size_t i = 1; i < out.size(); ++i) joined += "\n" + out[i];
  return joined;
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

// One space for each run of spaces and tabs, so that " ?" in the rules below
// stands for any number of them.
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
  // From here on " ?" and not \s*, which also matches line breaks: it would
  // join a number to the next line, and scan a long run of line breaks again
  // from each of them.
  // Group 2: the number, with or without thousands commas. Group 6: 万, 亿.
  static const std::regex kYuanNumber(
      R"((¥|￥) ?(([0-9]{1,3}(,[0-9]{3})+(?![0-9])|[0-9]+)(\.[0-9]+)?))"
      R"((?: ?(万亿|万|亿))?(?:元)?)");
  static const std::regex kYuan(R"(¥|￥)");
  static const std::regex kPercentRange(
      R"(([0-9]+(?:,[0-9]{3})*(?:\.[0-9]+)?) ?(?:%|％) ?- ?([0-9]+(?:,[0-9]{3})*(?:\.[0-9]+)?) ?(?:%|％))");
  static const std::regex kPercent(
      R"((([0-9]{1,3}(,[0-9]{3})+|[0-9]+)(\.[0-9]+)?) ?(%|％))");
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
