# matcha-icefall-tts

[![Latest release](https://img.shields.io/github/v/release/sherman-yang/matcha-icefall-tts?label=APK)](https://github.com/sherman-yang/matcha-icefall-tts/releases/latest)
[![License: GPL v3+](https://img.shields.io/badge/license-GPL--3.0--or--later-blue)](LICENSE)

**English** | [中文](README.zh-CN.md)

matcha-icefall-tts is an offline text-to-speech (TTS) engine for Android that
reads **mixed Chinese and English** text with one voice. Install the APK, choose
it in Android's settings, and apps that use the system's speech output can read
with it. The app has no internet permission.

It is built from [sherpa-onnx](https://github.com/k2-fsa/sherpa-onnx) with the
`matcha-icefall-zh-en` model. Since sherpa-onnx v2.0.0 the official APK of this
model skips every English word, because espeak-ng was removed
([upstream PR #4055](https://github.com/k2-fsa/sherpa-onnx/pull/4055)). This
build puts espeak-ng back, so English words are spoken.

![Chinese text with English words, such as "ChatGPT" and "Kubernetes", goes in, and one voice reads all of it offline](docs/social-preview.png)

**Download:** [latest APK](https://github.com/sherman-yang/matcha-icefall-tts/releases/latest) (arm64-v8a, Android 5.0 or
later; the recommended int8 APK of v2.0.4 is 53 MB)

## When to use it

- You listen to Chinese articles, chats or e-books that contain English names
  and terms.
- You want speech without an internet connection or a cloud account.
- You used the sherpa-onnx APK of this model and English went silent after 2.0.

Look for something else if you need several voices, a language other than
Chinese and English, iOS, or a phone with a 32-bit processor.

## Features

- 🗣️ **Reads any English word**, including names and new words (ChatGPT,
  Kubernetes), with the latest espeak-ng.
- 🀄 **Chinese numbers, dates and phone numbers** via the model's rule FSTs
  (`100` → 一百).
- 🔣 **Symbols read sensibly**: `¥100` → 一百元, `¥3.5亿` → 3.5亿元, `50%` → 百分之五十, `25℃` and
  `25°C` → 二十五度, `77℉` and `77°F` → 七十七华氏度, `a@b.com` →
  "A at B dot com"; emoji, invisible characters (e-mail preview padding) and
  Markdown markup (`#`, `**`, `|`, link targets) are skipped.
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
  than fp32 (macOS, six test passages), with no audible difference in a
  listening test.
- ✅ **Tested on every build**: 20 mixed sentences, 6 long passages, a
  symbol sentence, an e-mail with invisible padding, an overlong word,
  Markdown lines and a 40,000-byte line of unclosed links (within 15 s) must
  pass before a release is published.

## Install

1. Download an APK from the
   [latest release](https://github.com/sherman-yang/matcha-icefall-tts/releases/latest)
   (arm64-v8a, Android 5.0 or later). It holds two: the one whose file name
   ends in `-int8` (recommended: about half the size, faster, less memory)
   and the fp32 one with the original model precision. Only one can be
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

### Does it work offline?

matcha-icefall-tts works without any connection: the model, the vocoder and the
English data are inside the APK. The app has no internet permission, so it can't
send your text anywhere.

### Should I install the int8 or the fp32 APK?

Install int8, the file that ends in `-int8.apk`. For v2.0.4 it is 53 MB instead
of 131 MB, and a listening test found no audible difference. fp32 has the
original model files. Only one of them can be installed at a time.

### Why does an app say that English is not supported?

The engine tells Android that its language is Chinese, and reads the English
words inside that text. An app that asks the system for an English voice is
told that English is not supported. Choose Chinese in that app.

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

## Make it your own

Fork the repository to change what is read and how:

- **Symbols and units:** [`zh-en-symbols.cc`](patches/espeak-oov/zh-en-symbols.cc)
  turns `50%` or `25℃` into words. Add your own rule there.
- **Test sentences:** [`tests/zh-en-sentences.txt`](tests/zh-en-sentences.txt)
  is spoken in every build. Add a sentence from your field.
- **CPU type and sherpa-onnx version:** inputs of the workflow below.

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

| Component | Version |
|---|---|
| sherpa-onnx | `v2.0.4` (another tag may need an updated patch; the build then stops with an error) |
| espeak-ng | upstream master `fe4ad0a` (2026-12-15), pinned by git commit |
| ONNX Runtime | `1.32.0` (workflow input `onnxruntime_version`; sherpa-onnx v2.0.4 pins 1.28.2) |
| KISS FFT | master `de93ec3` (2026-11-15), pinned by git commit (sherpa-onnx pins `febd4ca`) |
| simple-sentencepiece | `v0.12`, pinned by git commit (sherpa-onnx pins v0.7) |
| kaldi-native-fbank | `v1.24.0` (sherpa-onnx pins v1.23.3) |
| Model | `matcha-icefall-zh-en` with the `vocos-16khz-univ.onnx` vocoder |

**fp32 or int8.** Each build produces two APKs. In the int8 one both models are
quantized to 8-bit weights; on the Mac, over the six test passages, it was
60% smaller in model files (124 → 49 MB), 36% faster and used 35% less peak
memory, with no audible difference in a listening test. Both have the same
package name, so installing one replaces the other.

## Build it yourself

1. Fork this repository and add the three signing secrets (see
   [Signing key](#signing-key)).
2. **Actions → build-tts-engine-apk → Run workflow** with:

| Input | Recommended | Meaning |
|---|---|---|
| `ref` | `v2.0.4` | sherpa-onnx release tag |
| `model_dir` | `matcha-icefall-zh-en` | TTS model |
| `abi` | `arm64-v8a` | CPU type |
| `espeak_oov` | `true` | Put espeak-ng back for English |
| `english_lexicon` | `false` | Also merge upstream's English lexicon (more memory, same pronunciation) |
| `model_precision` | `both` | `fp32` (original model files), `int8` (both models quantized by [`scripts/quantize-int8.py`](scripts/quantize-int8.py)), or `both` as two parallel jobs |
| `onnxruntime_version` | `1.32.0` | ONNX Runtime for the APK and the Linux test build (a [csukuangfj/onnxruntime-libs](https://github.com/csukuangfj/onnxruntime-libs/releases) release); the workflow unpacks the Android zip itself and accepts both of its folder layouts (1.31.0 and 1.32.0) |
| `shrink_code` | `true` | Turn on R8 code and resource shrinking for the app; keep rules protect every class the native code looks up by name, and the build fails if one is missing from the APK's code |
| `publish` | `true` | Publish a GitHub Release; `false` leaves the APKs in the run's artifacts only, e.g. for a test build |

A run that is started while another one is going waits for it to finish.
The APKs and test audio appear in the run's artifacts. The build jobs can only
read the repository and never see the signing key: a separate sign job signs
the APKs once every build job has passed, and a final publish job puts them in one GitHub Release tagged
`apk-<ref>-<abi>-<model_dir>[-en-lexicon][-espeak-oov]`: the int8 APK's file
name ends in `-int8`, and the test audio ends in `-fp32` or `-int8`.

## Signing key

APKs are signed with this repository's own key, stored as Actions secrets:

| Secret | Content |
|---|---|
| `SIGNING_KEYSTORE_B64` | base64 of the PKCS12 keystore |
| `SIGNING_KEY_ALIAS` | key alias |
| `SIGNING_KEYSTORE_PASSWORD` | keystore and key password |

Create one with `keytool -genkeypair -storetype PKCS12 -keyalg RSA -keysize 4096 -validity 10000 …`
and keep a backup: without it, the next APK cannot be installed over the
previous one. The keystore is never committed (`signing/` is in `.gitignore`).

## Details

<details>
<summary><b>What the espeak-oov patch changes</b></summary>

[`patches/espeak-oov/apply.py`](patches/espeak-oov/apply.py) edits the build's
copy of sherpa-onnx 2.x. Every edit is anchored on exact upstream text, so an
upstream release that moved the code fails the build instead of producing an
APK without English.

- **`apply.py native SHERPA_ONNX_DIR`**
  - adds `cmake/espeak-ng.cmake` and links espeak-ng into `sherpa-onnx-core`;
  - adds `espeak-oov.{h,cc}`: calls espeak-ng directly
    (`espeak_TextToPhonemesWithTerminator`, voice `en-us`, IPA), removes
    `(lang)` markers, keeps `ç` as one codepoint (the model's token), and
    applies the replacement table sherpa-onnx < 2.0 used for this model;
  - adds `zh-en-symbols.{h,cc}` (the symbol rules below);
  - `offline-tts-matcha-impl.h`: applies the symbol rules before the rule
    FSTs; for an English word missing from the lexicon it tries the IPA (`||`)
    lexicon, then espeak-ng, and only then skips it; splits a sentence of
    more than 400 phoneme ids at a word boundary (the acoustic model fails
    above about 1,000 ids with blanks, which aborted the engine); text with
    nothing to read gives 0.1 s of silence instead of an error;
  - `build-android-*.sh`: turns off the espeak-ng executable and tests;
  - `cmake/kissfft.cmake`, `cmake/simple-sentencepiece.cmake`: fetch the
    newer versions in the table above by git commit;
    `cmake/kaldi-native-fbank.cmake`: fetches v1.24.0.
- **`apply.py kotlin TtsEngine.kt`**
  - copies `<modelDir>/espeak-ng-data` out of the APK to the app's private
    storage on first launch (and
    after each update) and passes that path as `dataDir`;
  - removes the app's piper-phonemize library, used only when `usePhonemize`
    is on, which this model never sets (in the 2.0.2 APK it added a second
    espeak-ng-data and four `.so` files);
  - shows the GPL notice (copyright, no warranty, license, link to the source
    and licenses) on the app's main screen, as GPLv3 section 5(d) asks, and
    under it a build label, e.g. `Model: matcha-icefall-zh-en · int8 ·
    sherpa-onnx v2.0.4 · ONNX Runtime 1.32.0` (with `· R8` when
    `shrink_code` is on).
  - with `shrink_code`: turns on R8 for the release build and adds keep
    rules for `com.k2fsa.sherpa.onnx.**` and the Kotlin function interfaces.

</details>

<details>
<summary><b>Symbol rules</b></summary>

Applied in this order, before the Chinese number/date rules:

| Input | Becomes | Read as |
|---|---|---|
| emoji, pictographs, flags, dingbats (★ ✓) | removed | — |
| invisible characters: zero-width (U+200B–200F, U+2060–206F, U+FEFF), soft hyphen, U+034F, direction marks, Hangul fillers | removed | — |
| no-break and other special spaces (U+00A0, U+2000–200A, U+3000) | a space | — |
| Markdown at the start of a line: `#` headings, `>` quotes, `-` `*` `+` list markers | removed | the text |
| Markdown lines: ```` ``` ```` fences, `---` rules, `\|---\|---\|` table separators | removed | (0.1 s of silence if nothing else) |
| `**b**`, `__b__`, `*i*`, `~~s~~`, `` `c` `` | `b`, `i`, `s`, `c` | the text |
| `[text](url)`, `![alt](url)` | `text`, `alt` | the text, not the URL |
| `\| a \| b \|` table row | `a, b` | a pause between cells |
| `a@b.com` | `A at B dot com` | English |
| `https://x.io/a_b`, `www.…` | `X dot I O slash A underscore B` | English |
| `¥100`, `￥100` | `100元` | 一百元 |
| `¥1,299` (thousands commas) | `1299元` | one number |
| `¥100万`, `¥3.5亿` | `100万元`, `3.5亿元` | 元 after 万 or 亿 |
| other `¥` / `￥` | `元` | 元 |
| `50%`, `50％`, `1,234%` | `百分之50`, `百分之1234` | 百分之五十 |
| `℃`, `°C` (`25°C`) | `度` (`25度`) | 二十五度 |
| `℉`, `°F` (`77℉`, `77°F`) | `华氏度` (`77华氏度`) | 七十七华氏度 |
| other `°` (`90°`) | `度` (`90度`) | 九十度 |
| repeated spaces; spaces next to punctuation | one space; removed | (no extra pauses) |

In addresses, parts of one or two letters (`io`, `cn`, `uk`) are spelled out;
`edu` is the one three-letter exception, also spelled out (it is said
"E-D-U" in English); longer parts (`com`, `net`, `org`, names) are read as
words. Bare domains
such as `x.io` are not treated as URLs. `C#`, `C++`, `#tag`, `snake_case`,
`2**3**2`, `foo__bar__baz` and `__` inside a web address are not Markdown and
are left alone. The e-mail and percent rules skip an unbroken run of more than
256 characters, which keeps very long text fast. The inline Markdown rules (bold, italic,
strikethrough, code, links, images) run only on lines up to 4,096 bytes: on
some crafted lines their time grows with the square of the length (a
40,000-byte line took 14 s); longer lines keep their inline markup. Other symbols go to espeak-ng (`#`
hash, `©` copyright). A single letter is read by its name, including the
article "a".

</details>

<details>
<summary><b>Why espeak-ng instead of the English lexicon</b></summary>

Measured on macOS with the patched v2.0.4 CLI (2026-12-10):

- **Same pronunciation**: on 2,600 words in upstream's `lexicon-en-us.txt`,
  the lexicon and espeak-ng give identical phonemes.
- **Less memory**: the merged lexicon raises peak memory from about 270 MB to
  349 MB and adds 0.3–0.4 s to each load; espeak-ng adds 1–3 MB.
- **No skipped words**: the lexicon cannot read words it does not list.
- **Latest espeak-ng**: compared with the 2023 fork sherpa-onnx 1.x used, 66 of
  2,000 random words change, all `oɹ` → `ɔɹ` (record, performance); the
  model's phoneme set has `ɔ` and no plain `o`.

With `english_lexicon`, [`scripts/add-english-lexicon.py`](scripts/add-english-lexicon.py)
converts `lexicon-en-us.txt` with the same replacement table and merges it
into the model's `lexicon.txt`.

</details>

<details>
<summary><b>What every build is checked for</b></summary>

- **APK**: `libonnxruntime.so` is the requested ONNX Runtime version; the JNI
  library contains espeak; the espeak-ng data is the
  English-only set (`en_dict` present, `cmn_dict` absent); no
  `libpiper-phonemize-jni.so`. With `english_lexicon`, the lexicon has English
  entries.
- **Speech**, from a Linux build of the same patched source and the same ONNX
  Runtime version (shared libraries, like the APK): an English-only sentence, out-of-lexicon words (ChatGPT,
  Kubernetes), a symbol sentence (`¥`, `%`, `℃`, `°C`, `℉`, `°F`, `°`, an
  e-mail address, a URL, an emoji), an e-mail line with 186 groups of
  invisible padding, a 1,020-letter word, Markdown lines, a 40,000-byte line
  of unclosed links (must finish within 15 s), prices with thousands commas
  and 万/亿, 3,900 blanks before a word, a run with damaged espeak-ng data,
  [`tests/zh-en-sentences.txt`](tests/zh-en-sentences.txt) (20 sentences) and
  [`tests/zh-en-passages.txt`](tests/zh-en-passages.txt) (6 passages). The
  build fails if the engine fails or crashes, any English word is skipped, a
  symbol is read wrongly, or invisible characters or Markdown markup are left
  in the text.
  The int8 build runs these checks on the int8 models.
- **Downloads**: the model, the vocoder and ONNX Runtime must match the SHA-256
  in [`scripts/checksums.txt`](scripts/checksums.txt); other models and versions
  than the defaults give a warning instead.
- **Every push** ([`checks.yaml`](.github/workflows/checks.yaml)): the symbol
  rules ([`tests/symbols_test.cc`](tests/symbols_test.cc)) with both C++
  standard libraries, the patch on the default sherpa-onnx tag, and the syntax
  of the scripts.
- Builds without `espeak_oov` are checked with the same sherpa-onnx version
  from PyPI ([`scripts/check-english.py`](scripts/check-english.py)).

Release notes, written by [`scripts/release-notes.sh`](scripts/release-notes.sh),
list each APK with its model weights, size and SHA-256, the inputs, this
repository's commit, the run URL, the license and links to the Corresponding
Source; `LICENSE`, `THIRD_PARTY_NOTICES.md` and every file in `LICENSES/` are
attached. Running the same inputs again replaces the release's files and
notes; a run that builds only fp32 or only int8 leaves the other's files in
place.

</details>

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
