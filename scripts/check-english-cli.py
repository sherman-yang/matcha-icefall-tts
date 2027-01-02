#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
# Copyright (c) 2026 sherman-yang (matcha-icefall-tts)
"""Check a sherpa-onnx-offline-tts binary built with the espeak-oov patch.

Used for builds with the espeak-oov patch, which the PyPI wheel does not have.
Synthesizes, with matcha-icefall-zh-en:

  - every line of tests/zh-en-sentences.txt and tests/zh-en-passages.txt;
  - an English-only sentence of words that are in the upstream English lexicon;
  - an English sentence of words that are not (ChatGPT, Kubernetes, ...);
  - a sentence of symbols handled by the patch's Chinese symbol rules;
  - an e-mail preview line followed by 186 groups of invisible padding
    characters (U+034F U+200C U+00A0 U+00AD), as in marketing e-mails;
  - one 1,020-letter word, longer than the acoustic model accepts in one
    piece (the engine splits it);
  - Markdown lines (heading, list, quote, bold, italic, strikethrough, code,
    link, image, table, code fence) and a line with C#, C++, #tag, @user;
  - tests/markdown-answer.md, a whole Markdown text like an AI answer;
  - one 40,000-byte line of unclosed links "[-](", which takes regex-based
    Markdown rules time quadratic in the line length;
  - prices and a percentage with thousands commas, 万 and 亿;
  - a line that starts with 3,900 blanks;
  - an English word with an espeak-ng-data folder that has no phontab.

Fails if:
  - the binary fails on any line (this includes a crash);
  - sherpa-onnx logs "OOV word skipped" for any token that contains an ASCII
    letter (English must never be skipped);
  - the English-only sentence yields less than 1 second of audio;
  - the symbol sentence, after the symbol rules and the rule FSTs, does not
    contain each expected reading (一百元, 百分之五十, 二十五度, 十八度,
    七十七华氏度, 一百华氏度, 九十度, "A at B dot com", "X dot I O slash A
    underscore B"), still contains the emoji, or contains two spaces in a row
    or a space next to Chinese punctuation (each would add a pause);
  - the e-mail line still contains invisible characters after the symbol
    rules;
  - a Markdown line, after the symbol rules, still contains markup or a link
    target, or "C#", "C++", "#tag" or "@user" was changed;
  - the Markdown text, after the symbol rules, is not exactly the expected
    plain text;
  - the 40,000-byte line takes more than 15 seconds;
  - a price, after the symbol rules, is not the whole number followed by 元.

Writes to OUT_DIR: en-only.wav, en-oov.wav, symbols.wav, test-markdown.wav,
test-sentences.wav and test-passages.wav (each line, 0.8 s apart).

Usage:
  check-english-cli.py BINARY MODEL_DIR VOCODER DATA_DIR OUT_DIR
"""

import os
import re
import shutil
import subprocess
import sys
import tempfile
import time
import wave

HERE = os.path.dirname(os.path.abspath(__file__))
TESTS = os.path.join(HERE, "..", "tests")

EN_ONLY = "machine learning, artificial intelligence, Paris."
EN_OOV = "ChatGPT runs on my iPhone, Kubernetes and WiFi."
SYMBOLS = "价格¥100，涨幅50%，温度25℃，体感18°C，室外77°F，最高100℉，转90°，邮箱 a@b.com，网址 https://x.io/a_b 😀"
SYMBOL_EXPECT = [
    "一百元",
    "百分之五十",
    "二十五度",
    "十八度",
    "七十七华氏度",
    "一百华氏度",
    "九十度",
    "A at B dot com",
    "X dot I O slash A underscore B",
]
PADDING = "\u034f\u200c\u00a0\u00ad"
EMAIL = "You're all set! Stream FREE forever." + PADDING * 186 + "MAIN STREAM"
LONG_WORD = "Supercalifragilisticexpialidocious" * 30
MARKDOWN = [
    "# 标题 Heading",
    "- 列表项 one",
    "> 引用的话",
    "这是**粗体**和*斜体*，还有~~删除~~和`code`。",
    "请看[链接文字](https://example.com/a_b)和![图片](img.png)",
    "| 名称 | 数量 |",
    "|---|:---:|",
    "```python",
]
MARKUP = re.compile(r"[#*~`|\[\]]|\]\(|example|img|png|python")
MARKDOWN_ANSWER_EXPECT = """今天的部署计划。

1. 安装依赖：运行 npm install。
2. 打开官方文档，检查 API Gateway 的设置。

 服务, 状态。

 Redis, 正常。

备份 database。
更新 README。

Code omitted."""
KEEP = "C# and C++ #tag @user"
UNCLOSED_LINKS = "[-](" * 10000
MAX_UNCLOSED_LINKS_SECONDS = 15.0
PRICES = "原价¥1,299，房价¥100万，市值¥3.5亿，增长1,234%"
PRICES_EXPECT = "原价1299元，房价100万元，市值3.5亿元，增长百分之1234"
BLANKS = " " * 3900 + "hello"
MIN_EN_SECONDS = 1.0


def short(words, limit=10):
    """The first words of a list, so one long line cannot flood the CI log."""
    if len(words) <= limit:
        return str(words)
    return f"{words[:limit]} and {len(words) - limit} more"


def main() -> None:
    if len(sys.argv) != 6:
        sys.exit(__doc__)
    binary, d, vocoder, data_dir, out_dir = sys.argv[1:]
    os.makedirs(out_dir, exist_ok=True)
    work = tempfile.mkdtemp()
    failures = []

    def say(text, path, data_dir=data_dir, may_skip=False):
        cmd = [
            binary,
            f"--matcha-acoustic-model={d}/model-steps-3.onnx",
            f"--matcha-vocoder={vocoder}",
            f"--matcha-lexicon={d}/lexicon.txt",
            f"--matcha-tokens={d}/tokens.txt",
            f"--matcha-data-dir={data_dir}",
            f"--tts-rule-fsts={d}/phone-zh.fst,{d}/date-zh.fst,{d}/number-zh.fst",
            "--num-threads=2",
            "--debug=1",
            f"--output-filename={path}",
            text,
        ]
        r = subprocess.run(cmd, capture_output=True, text=True, errors="replace")
        log = r.stdout + r.stderr
        if r.returncode != 0:
            print(log[-4000:])
            sys.exit(f"sherpa-onnx-offline-tts failed for: {text[:60]}")
        with wave.open(path) as w:
            sec = w.getnframes() / w.getframerate()
        skipped = re.findall(r"OOV word skipped: '([^']*)'", log)
        english_skipped = [w for w in skipped if re.search(r"[A-Za-z]", w)]
        espeak = len(re.findall(r"espeak-ng OOV:", log))
        normalized = re.findall(r"After normalizing: (.*)", log)
        final_text = normalized[-1] if normalized else ""
        # The text may have several lines; the next log line starts with
        # "file.cc:function:line".
        symbol_rules = re.findall(
            r"After symbol rules: (.*?)(?=\n\S+\.(?:cc|h):\w+:\d+ |\Z)", log, re.S)
        symbol_text = symbol_rules[-1] if symbol_rules else ""
        print(f"{os.path.basename(path)}: {sec:.2f}s, espeak-ng {espeak}, "
              f"skipped {short(skipped)}  <- {text[:50]}")
        if english_skipped and not may_skip:
            failures.append(f"English skipped {short(english_skipped)} in: {text[:60]}")
        return sec, final_text, symbol_text

    def concat(paths, out):
        frames, params = b"", None
        for p in paths:
            with wave.open(p) as w:
                if params is None:
                    params = w.getparams()
                frames += w.readframes(w.getnframes())
                frames += b"\x00\x00" * int(params.framerate * 0.8)
        with wave.open(out, "wb") as w:
            w.setparams(params)
            w.writeframes(frames)

    en, _, _ = say(EN_ONLY, os.path.join(out_dir, "en-only.wav"))
    if en < MIN_EN_SECONDS:
        failures.append(f"English-only sentence produced {en:.2f}s of audio")
    say(EN_OOV, os.path.join(out_dir, "en-oov.wav"))

    _, sym_text, _ = say(SYMBOLS, os.path.join(out_dir, "symbols.wav"))
    print(f"    symbol sentence after normalization: {sym_text}")
    for want in SYMBOL_EXPECT:
        if want not in sym_text:
            failures.append(f"symbol sentence lacks {want!r}: {sym_text}")
    if "😀" in sym_text:
        failures.append("emoji was not removed from the symbol sentence")
    if "  " in sym_text or re.search(r" [，。！？；：、]|[，。！？；：、] ", sym_text):
        failures.append(f"extra spaces (pauses) in the symbol sentence: {sym_text!r}")

    _, _, email_text = say(EMAIL, os.path.join(work, "email.wav"))
    if any(c in email_text for c in PADDING):
        failures.append(f"invisible characters left in: {email_text[:80]!r}")
    say(LONG_WORD, os.path.join(work, "long-word.wav"))
    for i, line in enumerate(MARKDOWN, 1):
        _, _, md_text = say(line, os.path.join(work, f"markdown-{i}.wav"))
        print(f"    {line!r} -> {md_text!r}")
        if MARKUP.search(md_text):
            failures.append(f"Markdown left in {line!r}: {md_text!r}")
    with open(os.path.join(TESTS, "markdown-answer.md"), encoding="utf-8") as f:
        answer = f.read()
    _, _, answer_text = say(answer, os.path.join(out_dir, "test-markdown.wav"))
    print(f"    Markdown text: {answer_text!r}")
    if answer_text.strip() != MARKDOWN_ANSWER_EXPECT:
        failures.append(f"the Markdown text became {answer_text!r}")
    _, _, keep_text = say(KEEP, os.path.join(work, "keep.wav"))
    if keep_text.strip() != KEEP:
        failures.append(f"{KEEP!r} was changed to {keep_text!r}")
    start = time.monotonic()
    say(UNCLOSED_LINKS, os.path.join(work, "unclosed-links.wav"))
    took = time.monotonic() - start
    print(f"    40,000-byte line of unclosed links: {took:.1f}s")
    if took > MAX_UNCLOSED_LINKS_SECONDS:
        failures.append(f"40,000-byte line of unclosed links took {took:.1f}s")

    _, prices_final, prices_text = say(PRICES, os.path.join(work, "prices.wav"))
    print(f"    prices: {prices_text!r} -> {prices_final!r}")
    if prices_text != PRICES_EXPECT:
        failures.append(f"prices became {prices_text!r}, want {PRICES_EXPECT!r}")
    say(BLANKS, os.path.join(work, "blanks.wav"))

    damaged = os.path.join(work, "damaged-espeak-ng-data")
    shutil.copytree(data_dir, damaged)
    os.remove(os.path.join(damaged, "phontab"))
    say("你好 hello", os.path.join(work, "damaged.wav"), data_dir=damaged, may_skip=True)

    for name in ("sentences", "passages"):
        lines = open(os.path.join(TESTS, f"zh-en-{name}.txt"),
                     encoding="utf-8").read().splitlines()
        paths = []
        for i, line in enumerate(lines, 1):
            p = os.path.join(work, f"{name}-{i}.wav")
            say(line, p)
            paths.append(p)
        concat(paths, os.path.join(out_dir, f"test-{name}.wav"))

    if failures:
        print("FAILED:")
        for f in failures:
            print("  " + f)
        sys.exit(1)
    print("All English and symbol checks passed.")


if __name__ == "__main__":
    main()
