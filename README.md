# matcha-icefall-tts

[![Latest release](https://img.shields.io/github/v/release/sherman-yang/matcha-icefall-tts?label=APK)](https://github.com/sherman-yang/matcha-icefall-tts/releases/latest)
[![License: GPL v3+](https://img.shields.io/badge/license-GPL--3.0--or--later-blue)](LICENSE)

**English** | [中文](README.zh-CN.md)

matcha-icefall-tts is an offline text-to-speech (TTS) engine for Android that
reads Chinese, English and **mixed Chinese and English** text with one voice. Install the APK, choose
it in Android's settings, and apps that use the system's speech output can read
with it. The app has no internet permission.

- 📄 **Reads Markdown aloud:** answers from ChatGPT or Claude and `.md`
  documents, without reading the symbols.
- 🗣️ **Reads Chinese, English, or both in one sentence,** with one voice and no
  skipped words.
- 🪶 **Needs little memory:** the int8 models use 35% less peak memory than the
  original ones, and no large English word list is loaded.

It is built from [sherpa-onnx](https://github.com/k2-fsa/sherpa-onnx) with the
`matcha-icefall-zh-en` model. Since sherpa-onnx v2.0.0 the official APK of this
model skips every English word, because espeak-ng was removed
([upstream PR #4055](https://github.com/k2-fsa/sherpa-onnx/pull/4055)). This
build puts espeak-ng back, so English words are spoken.

![A Markdown text in Chinese and English, and three features: reads Markdown, Chinese and English, low memory use](docs/social-preview.png)

**Download:** [latest APK](https://github.com/sherman-yang/matcha-icefall-tts/releases/latest) (arm64-v8a, Android 5.0 or
later; int8: 53 MB, fp32: 131 MB)

## Listen / 试听

Turn the sound on: six mixed sentences, one in English, then a Markdown text.
This is the fp32 voice, recorded from the automatic build and not from a phone.

打开声音试听：六个中英文混合句、一句英文，然后是一段 Markdown 文本。这是 fp32
版的声音，来自自动构建，不是手机录音。

https://github.com/user-attachments/assets/228e815d-a7dc-4f9a-b5e9-3d354d7fab26

## When to use it

- You listen to articles, e-books, chats or phone notifications in Chinese, in
  English, or in both mixed.
- You often listen to AI answers in Markdown, from ChatGPT, Claude and others, or
  to Markdown documents and notes.
- You want speech without an internet connection or a cloud account.
- You used the sherpa-onnx APK of this model and English went silent after 2.0.

Look for something else if you need several voices, a language other than
Chinese and English, iOS, or a phone with a 32-bit processor.

## Read AI answers and Markdown

matcha-icefall-tts reads the text of a Markdown document and leaves out its
markup:

| Markdown | What you hear |
|---|---|
| `## 今天的部署计划` | 今天的部署计划, then a pause |
| ``1. **安装依赖**：运行 `npm install`。`` | 1. 安装依赖：运行 npm install。 |
| `打开[官方文档](https://example.com/docs)` | 打开官方文档 |
| `\| Redis \| 正常 \|` | Redis，正常 |
| `- [x] 备份 database` | 备份 database |
| a code block that starts with ```` ```bash ```` | "Code omitted" |

Every build speaks [a whole Markdown text](tests/markdown-answer.md) and fails
if the result differs by one character. Formulas are not read properly, a code
block that doesn't name its language is read aloud, and you don't hear whether a
task is ticked. The app you read in decides what it sends: Markdown or plain
text, and both are read.

## Features

- 📄 **Reads Markdown**: AI answers, `.md` documents and notes. Headings, lists,
  tables, links, bold and italic text are read without their symbols, and
  program code is announced as "Code omitted" instead of being read.
- 🗣️ **Reads any English word**, including names and new words (ChatGPT,
  Kubernetes), with the latest espeak-ng.
- 🀄 **Chinese numbers, dates and phone numbers** via the model's rule FSTs
  (`100` → 一百).
- 🔣 **Symbols read sensibly**: `¥100` → 一百元, `¥3.5亿` → 3.5亿元, `50%` → 百分之五十, `25℃` and
  `25°C` → 二十五度, `77℉` and `77°F` → 七十七华氏度, `a@b.com` →
  "A at B dot com"; emoji and invisible characters (e-mail preview padding)
  are skipped.
- 🛡️ **Doesn't crash on odd text**: a sentence of more than 400 phoneme ids
  (an overlong word included) is split at a word boundary, text with nothing
  to read gives 0.1 s of silence instead of an error, and the inline Markdown
  rules only run on lines up to 4 KB, so a crafted long line can't stall the
  engine. If a symbol rule or the English data fails, the rest is still read.
- ⚡ **Streaming**: speech starts after the first sentence, not the whole text.
- 🪶 **Lean**: English-only espeak-ng data (0.9 MB instead of 30.2 MB), no
  unused libraries, app code shrunk by R8 (17.4 → 2.7 MB), and about 79 MB
  less peak memory than an English-lexicon build (measured on macOS). The
  int8 APK's models are 60% smaller, 36% faster and use 35% less peak memory
  than fp32 (macOS, six test passages); fp32 sounds better.
- ✅ **Tested on every build**: 20 mixed sentences, 6 long passages, a
  symbol sentence, an e-mail with invisible padding, an overlong word,
  Markdown lines, a whole Markdown text and a 40,000-byte line of unclosed links (within 15 s) must
  pass before a release is published.

## Install

1. Download an APK from the
   [latest release](https://github.com/sherman-yang/matcha-icefall-tts/releases/latest)
   (arm64-v8a, Android 5.0 or later). It holds two: the one whose file name
   ends in `-int8` needs less memory and is smaller and faster, and the one
   that ends in `-fp32` sounds better. Choose what matters more to you. Only one can be
   installed at a time.
2. If the official sherpa-onnx TTS engine is installed, uninstall it first:
   the signing key is different. Later releases from this repository install
   over each other.
3. **Settings → Text-to-speech output** → choose the sherpa-onnx engine.

On first launch the engine copies its espeak-ng data (7 files) to the app's
private storage; it does so again only after an update.

## Questions

### Why does the sherpa-onnx TTS engine skip English words?

sherpa-onnx v2.0.0 removed espeak-ng, and the `matcha-icefall-zh-en` model's own
word list has no English. Every English word is then logged as
`OOV word skipped` and stays silent. matcha-icefall-tts adds espeak-ng back for
exactly those words.

### Can it read answers from ChatGPT or Claude?

Yes. matcha-icefall-tts reads Markdown, the format these answers are written in:
headings, lists, tables, links and bold text are read without their symbols, and
program code is announced as "Code omitted" instead of being read.

### Does it work offline?

matcha-icefall-tts works without any connection: the model, the vocoder and the
English data are inside the APK. The app has no internet permission, so it can't
send your text anywhere.

### Should I install the int8 or the fp32 APK?

It depends on what you need:

- **int8 saves memory.** It uses 35% less peak memory, is faster, and is 53 MB
  instead of 131 MB. Choose it for a phone with little memory. Its file
  name ends in `-int8.apk`.
- **fp32 sounds better.** It has the original model files at full precision.
  Choose it if your phone has enough memory.

Only one of them can be installed at a time. To switch, install the other one
over it.

### Why does an app say that English is not supported?

The engine tells Android that its language is Chinese, so an app that asks the
system for an English voice is told that English is not supported. Choose
Chinese in that app: English text is read as well, from single words to whole
articles.

### Can I use it in a commercial product?

The code is GPL-3.0-or-later, so a product that contains it has to follow the
GPL. The model is published under Apache-2.0, but its training data may include
a dataset for non-commercial use only. Ask the model's author first; details are
in [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md#training-data-of-the-model).

## Limits

- One voice, 16 kHz audio, Chinese and American English only.
- Releases contain arm64-v8a APKs. The workflow can build other CPU types.
- English pronunciation comes from espeak-ng's rules, so unusual names can
  sound wrong.
- Updates are APK downloads: there is no store page and no automatic update.
- The app writes the text it reads to Android's system log, as the upstream app
  does. Other normal apps can't read that log, but a bug report contains it.

## How it works

```
text ─► symbol rules ─► Chinese number/date rules ─┬► Chinese lexicon (pinyin)
                                                   └► espeak-ng (English, en-us)
     ─► matcha acoustic model ─► vocos vocoder ─► audio
```

The workflow checks out upstream sherpa-onnx at a release tag, applies
[`patches/espeak-oov`](patches/espeak-oov) to the build's copy, builds the APK
for one model and one CPU type, signs it, tests it and publishes it as a
GitHub Release. This repository never stores or changes upstream source.

## Report a problem, contribute

Something is read wrongly? [Open an issue](https://github.com/sherman-yang/matcha-icefall-tts/issues/new/choose) with the exact
text and what you heard; Chinese or English is fine. [CONTRIBUTING.md](CONTRIBUTING.md)
shows the first change step by step, and [SECURITY.md](SECURITY.md) how to
report a security problem. If the engine reads your text well, a star helps
others with the same problem find it.

## License

[GPL-3.0-or-later](LICENSE). Code adapted from sherpa-onnx keeps its
[Apache-2.0](LICENSES/Apache-2.0.txt) notices, and every source file has an
SPDX line.
The APKs contain espeak-ng (GPL-3.0-or-later), so they are distributed under
the GPL; their source is this repository at the commit in each release's
notes, plus the sherpa-onnx tag and espeak-ng commit named there.
[THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md) lists every component in the
APK with its version, copyright and license, and [`LICENSES/`](LICENSES) holds
the license texts; both are attached to every release, and the app's main
screen shows the GPL notice. The model and vocoder are published on ModelScope
under Apache-2.0. The model was fine-tuned from
[one](https://modelscope.cn/models/dengcunqin/matcha_tts_zh_en) whose card names
icefall's "baker tts" example, and the dataset of that example is for
non-commercial use only; the cards do not say whether its recordings were
used. Ask the model's author before using it commercially (details in
[THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md#training-data-of-the-model)).
