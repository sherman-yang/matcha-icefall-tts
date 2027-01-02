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

  // Just under the longest line that the inline Markdown rules look at
  auto repeat = [](const std::string &s) {
    std::string out;
    while (out.size() + s.size() < 4090) out += s;
    return out;
  };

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
      {"¥100\n万科涨停", "100元\n万科涨停"},
      {"¥\n100 人", "元\n100 人"},
      // Percentages
      {"50%", "百分之50"},
      {"10%-20%", "百分之10到百分之20"},
      {"12.5 ％ - 20%", "百分之12.5到百分之20"},
      {"一月 10%\n-5%", "一月 百分之10\n-百分之5"},
      {"10%-\n20%", "百分之10-\n百分之20"},
      {"共 50\n% 是符号", "共 50\n% 是符号"},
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
      {"**外层 *内层* 文字**", "外层 内层 文字"},
      {"***重点***：好", "重点：好"},
      {"_斜体_ 文字", "斜体 文字"},
      {"snake_case _private_ x", "snake_case private x"},
      {"看 src/_a_/b", "看 src/_a_/b"},
      {"https://x.io/_a_/b",
       " X dot I O slash underscore A underscore slash B "},
      {"[链接](https://a.com/x_(y))", "链接"},
      {"[a](b) (c)", "a (c)"},
      {"![图](a.png)后[b](c)", "图后b"},
      {"- [x] 更新 README", "更新 README"},
      {"- [ ] 写测试", "写测试"},
      {"1. [X] done", "1. done"},
      {"arr[1] [x] y", "arr[1] [x] y"},
      {"脚注[^1]和[^note2]。", "脚注和。"},
      {"[^1]: 说明", " 说明"},
      {"正则[^0-9]+和[^abc]", "正则[^0-9]+和[^abc]"},
      // HTML
      {"第一行<br>第二行<br/>", "第一行, 第二行, "},
      {"<b>重点</b> H<sub>2</sub>O", "重点 H2O"},
      {"<li>甲</li><li>乙</li>", " 甲 乙 "},
      {"<a href=\"x\">链接</a>", "链接"},
      {"<https://x.io>", " X dot I O "},
      {"List<String> Map<A> a < b and c > d",
       "List<String> Map<A> a < b and c > d"},
      // Pauses after headings, list items and table rows
      {"# 标题\n正文", "标题。\n正文"},
      {"## 完成！\n正文", "完成！\n正文"},
      {"## 他说“好。”\n正文", "他说“好。”\n正文"},
      {"第一章\n正文", "第一章\n正文"},
      {"1. 甲\n2. 乙", "1. 甲。\n2. 乙"},
      {"- 一个很长的\n  列表项\n- 乙\n\n好",
       "一个很长的\n 列表项。\n乙。\n\n好"},
      {"- https://x.io\n- 乙", " X dot I O。\n乙"},
      {"| 服务 | 状态 |\n|---|---|\n| Redis | 正常 |\n完",
       " 服务, 状态。\n\n Redis, 正常。\n完"},
      {"- 甲\r\n- 乙\r\n", "甲。\n乙。\n"},
      // Code blocks
      {"运行\n```bash\nnpm i\n```\n完成", "运行。\nCode omitted.\n完成"},
      {"运行：\n\n```js title=\"a\"\nx\n```", "运行：\n\nCode omitted."},
      {"```py\na\n```\n中间\n~~~C++\nb\n~~~", "Code omitted.\n中间。\nCode omitted."},
      {"看\n```\n目录 a\n```\n好", "看\n\n目录 a\n\n好"},
      {"```text\n你好\n```", "\n你好\n"},
      {"看\n```python\nx=1\n后文", "看\n\nx=1\n后文"},
      {"x=1\n```\n正文\n```py\ny\n```\n尾", "x=1\n\n正文。\nCode omitted.\n尾"},
      {"```py\na\n正文\n```js\nb\n```\n尾", "\na\n正文。\nCode omitted.\n尾"},
      {"````md\n```py\na\n```\n````", "\nCode omitted.\n"},
      {"```a``` 和 ~~~b", "a 和 ~~~b"},
      // Unclosed markup on a long line must stay fast
      {repeat("[a]("), repeat("[a](")},
      {repeat("<b "), repeat("<b ")},
      {repeat("_a "), repeat("_a ")},
      {repeat("[^a"), repeat("[^a")},
      {repeat("<a href"), repeat("<a href")},
      {"[a](" + repeat("("), "[a](" + repeat("(")},
      {repeat("```py\n"), std::string(repeat("```py\n").size() / 6, '\n')},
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
