// sherpa-onnx/csrc/zh-en-symbols.h
//
// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (c) 2026 sherman-yang (matcha-icefall-tts)
//
// Rewrites symbols in mixed Chinese/English text into words before text
// normalization, for the matcha-icefall-zh-en model. Added by the
// matcha-icefall-tts build patch (patches/espeak-oov); not part of upstream
// sherpa-onnx.

#ifndef SHERPA_ONNX_CSRC_ZH_EN_SYMBOLS_H_
#define SHERPA_ONNX_CSRC_ZH_EN_SYMBOLS_H_

#include <string>

namespace sherpa_onnx {

// Applied in this order:
//   1. emoji, pictographs, flags, dingbats, variation selectors and
//      invisible format characters (zero-width characters, soft hyphen,
//      direction marks, e-mail preview padding) are removed; no-break and
//      other special spaces become a space;
//   2. Markdown markup is removed and the text it marks up is kept:
//      headings (#), quotes (>), list markers (- * +), task boxes ([ ] [x]),
//      code fences, rules and table separator lines are dropped; **bold**,
//      *italic*, __bold__, _italic_, ~~strike~~ and `code` keep their text;
//      [text](url) and ![alt](url) keep text / alt; common HTML tags and
//      footnote marks ([^1]) are dropped, and <br> becomes a pause (these
//      inline rules only on lines up to 4,096 bytes); the | between table
//      cells becomes a pause; headings, list items and table rows end with a
//      pause; a code block that names its language (```python) is read as
//      "Code omitted." if its end is in the text too, other blocks are read;
//      C#, C++, #tag, snake_case, 2**3**2, foo__bar__baz, List<String> and
//      __ inside a web address are left alone;
//   3. e-mail addresses: '@' -> at, '.' -> dot, '_' -> underscore,
//      '-' -> dash, '+' -> plus; parts of one or two letters and "edu" are
//      spelled letter by letter (a@b.com -> "A at B dot com");
//   4. http(s):// and www. URLs: the scheme is dropped, then the same as
//      e-mail plus '/' -> slash, ':' -> colon, other punctuation not read
//      (https://x.io/a_b -> "X dot I O slash A underscore B");
//   5. ¥ / ￥ before a number -> the number + 元, after 万 or 亿 if there is
//      one, without thousands commas (¥100 -> 100元, ¥1,299 -> 1299元,
//      ¥3.5亿 -> 3.5亿元); any other ¥ / ￥ -> 元;
//   6. a number followed by % or ％ -> 百分之 + the number, without thousands
//      commas (50% -> 百分之50), and two of them with a hyphen between -> a range
//      (10%-20% -> 百分之10到百分之20);
//   7. ℃ and °C -> 度, ℉ and °F -> 华氏度 (25°C -> 25度,
//      25°F -> 25华氏度); any other ° -> 度 (90° -> 90度);
//   8. runs of spaces become one space, and spaces next to Chinese or
//      sentence punctuation are removed (no extra pauses).
// Digits are left as digits; the model's rule FSTs turn them into Chinese.
// Rules 3 and 6 skip an unbroken run of more than 256 characters.
// If a rule fails (std::regex_error), the text is returned unchanged.
std::string NormalizeSymbolsZhEn(const std::string &text);

}  // namespace sherpa_onnx

#endif  // SHERPA_ONNX_CSRC_ZH_EN_SYMBOLS_H_
