// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (c) 2026 sherman-yang (matcha-icefall-tts)
//
// Stand-in for sherpa-onnx's text-utils.h, for tests/symbols_test.cc only:
// the two conversions that zh-en-symbols.cc uses, for valid UTF-8.
#pragma once

#include <cstdint>
#include <string>

namespace sherpa_onnx {

inline std::u32string Utf8ToUtf32(const std::string &s) {
  std::u32string out;
  for (size_t i = 0; i < s.size();) {
    uint8_t b = static_cast<uint8_t>(s[i]);
    int more = b < 0x80 ? 0 : b < 0xE0 ? 1 : b < 0xF0 ? 2 : 3;
    char32_t c = more == 0 ? b : b & (0x3F >> more);
    for (int k = 1; k <= more && i + k < s.size(); ++k) {
      c = (c << 6) | (static_cast<uint8_t>(s[i + k]) & 0x3F);
    }
    out.push_back(c);
    i += more + 1;
  }
  return out;
}

inline std::string Utf32ToUtf8(const std::u32string &s) {
  std::string out;
  for (char32_t c : s) {
    if (c < 0x80) {
      out.push_back(static_cast<char>(c));
    } else if (c < 0x800) {
      out.push_back(static_cast<char>(0xC0 | (c >> 6)));
      out.push_back(static_cast<char>(0x80 | (c & 0x3F)));
    } else if (c < 0x10000) {
      out.push_back(static_cast<char>(0xE0 | (c >> 12)));
      out.push_back(static_cast<char>(0x80 | ((c >> 6) & 0x3F)));
      out.push_back(static_cast<char>(0x80 | (c & 0x3F)));
    } else {
      out.push_back(static_cast<char>(0xF0 | (c >> 18)));
      out.push_back(static_cast<char>(0x80 | ((c >> 12) & 0x3F)));
      out.push_back(static_cast<char>(0x80 | ((c >> 6) & 0x3F)));
      out.push_back(static_cast<char>(0x80 | (c & 0x3F)));
    }
  }
  return out;
}

}  // namespace sherpa_onnx
