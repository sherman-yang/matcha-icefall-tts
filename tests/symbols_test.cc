// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (c) 2026 sherman-yang (matcha-icefall-tts)
//
// Test of the symbol rules in patches/espeak-oov/zh-en-symbols.cc.
// scripts/test-symbols.sh builds and runs it.

#include <chrono>
#include <cstdio>
#include <string>
#include <vector>

#include "sherpa-onnx/csrc/zh-en-symbols.h"

// Far more than any case needs; rules that take quadratic time need longer.
constexpr double kMaxSeconds = 1.0;

int main() {
  struct Case {
    std::string in;
    std::string want;
  };
  const std::string blanks(3900, ' ');
  std::string wide;  // ideographic spaces, which the rules turn into blanks
  for (int i = 0; i < 1000; ++i) wide += "\u3000";

  const std::string letters(40000, 'a');
  const std::string digits(40000, '1');
  const std::string breaks(40000, '\n');

  const std::vector<Case> cases = {
      // Prices
      {"¥100", "100元"},
      {"￥ 99.5", "99.5元"},
      {"价格¥1,299，包邮", "价格1299元，包邮"},
      {"¥12,345.60", "12345.60元"},
      {"¥1,234,567", "1234567元"},
      {"¥100万", "100万元"},
      {"¥3.5亿", "3.5亿元"},
      {"¥2 万亿", "2万亿元"},
      {"¥3万元", "3万元"},
      {"¥100元", "100元"},
      {"¥100 and more", "100元 and more"},
      {"人民币¥", "人民币元"},
      // Percentages
      {"50%", "百分之50"},
      {"10%-20%", "百分之10到百分之20"},
      {"12.5 ％ - 20%", "百分之12.5到百分之20"},
      {"一月 10%\n-5%", "一月 百分之10\n-百分之5"},
      {"1,234%", "百分之1234"},
      {"涨了 12.5 ％。", "涨了 百分之12.5。"},
      {"1,234 items", "1,234 items"},
      // Temperatures and degrees
      {"25℃和77°F，转90°", "25度和77华氏度，转90度"},
      // Addresses
      {"邮箱 a@b.com，谢谢", "邮箱 A at B dot com，谢谢"},
      {"https://x.io/a_b", " X dot I O slash A underscore B "},
      // Markdown
      {"|---|:---:|", ""},
      {"| --- | --- |  ", ""},
      {"---|---", ""},
      {"| a | b |", " a, b "},
      {"**粗体**和`code`", "粗体和code"},
      {"C# and C++ #tag", "C# and C++ #tag"},
      {"word**bold**word", "wordboldword"},
      {"第**3**章", "第3章"},
      {"2**3**2", "2**3**2"},
      {"2**3**2 and **bold**", "2**3**2 and bold"},
      {"__粗__体和__bold__ text", "粗体和bold text"},
      {"foo__bar__baz", "foo__bar__baz"},
      {"https://x.io/__init__.py",
       " X dot I O slash underscore underscore init underscore underscore dot "
       "P Y "},
      {"__https://x.io/a__", " X dot I O slash A "},
      // Long unbroken runs: left alone, without stopping the rules elsewhere
      {letters, letters},
      {digits + "%，50%", digits + "%，百分之50"},
      {letters + " a@b.com", letters + " A at B dot com "},
      {breaks + "25℃", breaks + "25度"},
      // Long runs of blanks: must neither throw nor stop the other rules
      {blanks + "hello", " hello"},
      {wide + "¥5", " 5元"},
      {blanks, " "},
      {"|" + blanks + "x", " x"},
  };

  int failed = 0;
  for (const auto &c : cases) {
    auto start = std::chrono::steady_clock::now();
    std::string got = sherpa_onnx::NormalizeSymbolsZhEn(c.in);
    std::chrono::duration<double> took =
        std::chrono::steady_clock::now() - start;
    if (took.count() > kMaxSeconds) {
      ++failed;
      std::printf("FAILED '%.60s': took %.1f s\n", c.in.c_str(), took.count());
    } else if (got != c.want) {
      ++failed;
      std::printf("FAILED '%.60s': got '%.80s', want '%.80s'\n", c.in.c_str(),
                  got.c_str(), c.want.c_str());
    }
  }
  std::printf("%d of %d symbol rule cases passed\n",
              static_cast<int>(cases.size()) - failed,
              static_cast<int>(cases.size()));
  return failed == 0 ? 0 : 1;
}
