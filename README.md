# matcha-icefall-tts

Builds the [sherpa-onnx](https://github.com/k2-fsa/sherpa-onnx) Android TTS
engine APK for the Chinese+English model `matcha-icefall-zh-en` with GitHub
Actions, from an upstream release tag, so that it speaks English as well as
Chinese.

## Why

The model's `lexicon.txt` has no English words. Up to sherpa-onnx v1.13.8,
English words were converted to phonemes by espeak-ng (the model ships
`espeak-ng-data/`). sherpa-onnx v2.0.0 removed espeak-ng (upstream commit
`0b3647632`, PR #4055), and the official 2.x APK loads only the model's own
lexicon, so it skips every English word.

Ways to get English back, all supported by the workflow:

| Build | English comes from | Words not covered |
|---|---|---|
| **`ref=v2.0.4`, `espeak_oov=true`, `english_lexicon=false` (recommended)** | espeak-ng (patched back in, pinned to the latest upstream commit) for every English word | none: espeak reads any spelling |
| `ref=v1.13.8` | espeak-ng, built into v1.13.8 | none |
| `ref=v2.0.x`, `english_lexicon=true` | upstream `lexicon-en-us.txt`, converted and merged into the model's `lexicon.txt` | skipped (names, rare words, typos, hyphenated words without their own entry) |
| `ref=v2.0.x`, `english_lexicon=true`, `espeak_oov=true` | the lexicon first; espeak-ng for words not in it | none |

Why the recommended build leaves out the English lexicon (measured on macOS
with the patched v2.0.4 CLI, 2026-12-10):

- For words that are in `lexicon-en-us.txt`, the lexicon and espeak-ng give
  the model the same phonemes: identical on 2,600 words (600 frequent, 2,000
  random). The lexicon was evidently generated with the same espeak-ng.
- The merged lexicon raises peak memory from about 270 MB to 349 MB and adds
  0.3–0.4 s to each load; espeak-ng itself adds 1–3 MB.
- The lexicon matches the old espeak-ng fork; with the latest espeak-ng its
  "or" words (record, performance, …) would differ from espeak's output.

## English lexicon for sherpa-onnx 2.x

`scripts/add-english-lexicon.py ZH_LEXICON TOKENS EN_LEXICON` appends English
entries to the model's lexicon:

- Source: upstream release asset `tts-models/lexicon-en-us.txt`
  (`word || p1 p2 …`, raw espeak IPA).
- Before 2.0, sherpa-onnx rewrote espeak IPA for this model with a fixed
  replacement table (`kReplacements` in `sherpa-onnx/csrc/matcha-tts-lexicon.cc`,
  upstream PR #2853: `eɪ→A`, `aɪ→I`, `ɔɪ→Y`, `oʊ/əʊ→O`, `aʊ→W`, `tʃ→ʧ`,
  `dʒ→ʤ`, `ɝ→ɜɹ`, `ɚ→əɹ`, `ː` removed, `g→ɡ`, `r→ɹ`, `e→ɛ`). 2.x does not,
  so the script applies the same table in the same order, then keeps only
  codepoints that exist in `tokens.txt` (`̩`, `ɬ`, `̧` are dropped, as before 2.0).
- Multi-word entries are skipped: the lexicon format cannot carry the space
  token between words, and pre-2.0 phonemized one word at a time.
- Entries go into the same `lexicon.txt` rather than a second file, because
  sherpa-onnx keeps the longest-phrase limit of the last lexicon file loaded.
- The script refuses to run twice on the same file.

Lookups are case-insensitive, so `US` and `us` share one pronunciation.

## espeak-ng for words not in the lexicon (sherpa-onnx 2.x)

`patches/espeak-oov/apply.py` patches the runner's copy of sherpa-onnx 2.x so
that the matcha zh-en frontend sends English words that are not in the
lexicon to espeak-ng instead of skipping them, and rewrites common symbols:

- `apply.py native SHERPA_ONNX_DIR`:
  - adds `cmake/espeak-ng-for-piper.cmake` and `cmake/piper-phonemize.cmake`
    (copies in `patches/espeak-oov/cmake/`), includes them when TTS is
    enabled and links `piper_phonemize` into `sherpa-onnx-core`;
  - adds `sherpa-onnx/csrc/espeak-oov.{h,cc}`: initializes espeak-ng with the
    matcha `data_dir`, phonemizes one word with voice `en-us`, and applies the
    same replacement table as `scripts/add-english-lexicon.py`;
  - adds `sherpa-onnx/csrc/zh-en-symbols.{h,cc}` (Chinese symbol rules, below);
  - `offline-tts-matcha-impl.h`: when `data_dir` is set, initializes espeak-ng
    and applies the symbol rules at the start of `NormalizeText` (before the
    rule FSTs); at the two "OOV word skipped" branches of
    `TokenizeFromLexiconStr` it first looks the word up in the IPA (`||`)
    lexicon (so parts of hyphenated words find their English entries), then
    asks espeak-ng, and only then skips it;
  - `build-android-*.sh`: turns off the espeak-ng / piper-phonemize
    executables and tests.
- `apply.py kotlin TtsEngine.kt`:
  - copies `<modelDir>/espeak-ng-data` from the APK assets to the app's
    external files directory (again only after an install or update) and
    passes that absolute path as `dataDir`;
  - removes the piper-phonemize library (`com.github.csukuangfj.piper-phonemize`)
    from `app/build.gradle.kts` and `TtsEngine.kt`. The upstream app uses it
    only when `usePhonemize` is true, which matcha-icefall-zh-en never sets;
    it brought its own espeak-ng, a second full `espeak-ng-data` in the APK
    assets and `libpiper-phonemize-jni.so` for four CPU types (in the 2.0.2
    APK: 17.1 MB of espeak-ng-data in two copies, about 3.5 MB of `.so`).
    `TtsEngine.phonemize()` now throws `UnsupportedOperationException`.

### Versions

| Component | Version | Why |
|---|---|---|
| espeak-ng | upstream `espeak-ng/espeak-ng` master `5790a03` (2026-12-10), pinned by git commit in `patches/espeak-oov/cmake/espeak-ng-for-piper.cmake` (fetched with `git fetch --depth 1` and verified with `git rev-parse HEAD`; GitHub's generated zip for a commit is not byte-identical everywhere, so its SHA-256 cannot be pinned) | Latest. Compared with the fork sherpa-onnx 1.x used (`csukuangfj/espeak-ng` `ed530aa`, based on `rhasspy/espeak-ng`, which branched from upstream on 2023-05-20), 66 of 2,000 random words change, all `oɹ` → `ɔɹ` (record, performance, California); the model's English phoneme set (gruut en-us) has `ɔ` and no plain `o`. |
| piper-phonemize | `csukuangfj/piper-phonemize` `f3ff95a` | v1.6.1 has the same `src/phonemize.cpp`, but its CMake fetches its own copy of the old espeak-ng fork, which conflicts with the pinned espeak-ng. |
| espeak-ng-data | built from the pinned espeak-ng by `scripts/build-espeak-ng-data.sh`, English only | The library and its compiled data must match, so the model's own `espeak-ng-data` (from the old fork) is replaced. |

`scripts/build-espeak-ng-data.sh OUT_DIR` reads the repository and commit from
the CMake file, fetches and verifies that commit, builds espeak-ng and copies
the 7 files voice `en-us` needs:
`phontab`, `phonindex`, `phondata`, `intonations`, `en_dict`, `lang/gmw/en`,
`lang/gmw/en-US` (0.9 MB instead of 30.2 MB for all languages). Chinese is
read from the model's own lexicon, so no other language data is used; the
trimmed data gave identical output to the full data on 2,000 words, 20
sentences and 6 passages.

### Chinese symbol rules

`NormalizeSymbolsZhEn` (in `zh-en-symbols.cc`) runs before the rule FSTs, in
this order:

| Input | Becomes | Then read as |
|---|---|---|
| emoji, pictographs, flags, dingbats (★ ✓), variation selectors | removed | — |
| e-mail `a@b.com` | `A at B dot com` (`_` underscore, `-` dash, `+` plus) | English |
| `https://x.io/a_b`, `www.…` | `X dot I O slash A underscore B` (scheme dropped; `:` colon) | English |
| `¥100`, `￥100` | `100元` | 一百元 |
| other `¥` / `￥` | `元` | 元 |
| `50%`, `50％` | `百分之50` | 百分之五十 |
| `℃`, `℉` | `摄氏度`, `华氏度` | — |
| runs of spaces; spaces next to Chinese or sentence punctuation | one space; removed | (no extra pauses) |

In e-mail addresses and URLs, parts of one or two letters (`a`, `io`, `cn`,
`ca`, `uk`, `ai`) and `edu` are spelled letter by letter; longer parts (`com`,
`net`, `org`, `gov`, names) are read as words. Bare domains without
`http(s)://` or `www.` (e.g. `x.io`) are not treated as URLs.

Other symbols still go to espeak-ng and are read as English words (`#` hash,
`©` copyright, `→` right arrow). A single letter is read by its letter name,
including the English article "a".

Every edit is anchored on exact upstream text and stops the build if the
anchor is missing, so a new upstream release that moved the code fails loudly
instead of producing an APK without the fallback.

espeak-ng is GPL-3.0. An APK built with `espeak_oov` contains GPL code, which
is fine for personal use; distributing it brings GPL obligations.

## What the workflow does

`.github/workflows/build-apk.yaml` (manual trigger, **Actions → build-tts-engine-apk → Run workflow**).
Inputs: `ref` (default `v1.13.8`), `model_dir` (default `matcha-icefall-zh-en`),
`abi` (default `arm64-v8a`), `english_lexicon` (default `false`), `espeak_oov`
(default `false`).

1. Checks out this repo and `k2-fsa/sherpa-onnx` at `ref`. Upstream source is
   not modified; only the runner's temporary copy of
   `scripts/apk/generate-tts-apk-script.py` and
   `scripts/apk/build-apk-tts-engine.sh.in` is patched so that just one model
   and one ABI are built, and, with `english_lexicon`, so that
   `scripts/add-english-lexicon.py` runs on the model right after it is
   unpacked into the APK assets. With `espeak_oov`, `patches/espeak-oov` is
   applied to the native code before the build,
   `scripts/build-espeak-ng-data.sh` builds the English-only
   `espeak-ng-data`, which replaces the model's own copy in the APK assets,
   and `TtsEngine.kt` is patched after the build script's own
   `git checkout .`.
2. Runs upstream's `build-apk-tts-engine.sh` with the runner's preinstalled
   Android NDK (`$ANDROID_NDK_LATEST_HOME`).
3. Checks the APK: with `english_lexicon`, that `assets/<model>/lexicon.txt`
   has English (`||`) entries; with `espeak_oov` or without
   `english_lexicon`, that it contains `espeak-ng-data/` and the JNI library
   references espeak; with `espeak_oov`, that the data is the English-only set
   (`en_dict` present, `cmn_dict` absent) and that neither
   `libpiper-phonemize-jni.so` nor a top-level `assets/espeak-ng-data/` is
   left.
4. Signs the APK with `zipalign` + `apksigner` from the runner's Android
   build-tools, using this repo's signing key.
5. For `matcha-icefall-zh-en`:
   - without `espeak_oov`: installs the same sherpa-onnx version from PyPI,
     runs `scripts/check-english.py` on a mixed Chinese+English sentence and an
     English-only sentence, prints how many `OOV word skipped` lines
     sherpa-onnx logged, and fails if the English-only audio is shorter than
     1 second;
   - with `espeak_oov` (the PyPI wheel lacks the patch): builds
     `sherpa-onnx-offline-tts` for Linux from the patched source with shared
     libraries, as in the APK (`libonnxruntime.so` separate; a fully static
     x86_64 build crashed with `free(): invalid pointer`), and runs
     `scripts/check-english-cli.py` with the English-only `espeak-ng-data`. It
     reads an English-only sentence, a sentence of words not in the English
     lexicon (`ChatGPT`, `Kubernetes`, …), a symbol sentence, and every line
     of `tests/zh-en-sentences.txt` (20 mixed sentences) and
     `tests/zh-en-passages.txt` (6 long passages). It fails if any token with
     an English letter is skipped, if the English-only audio is shorter than
     1 second, or if the symbol sentence does not read as 一百元, 百分之五十,
     二十五摄氏度, "A at B dot com" and "X dot I O slash A underscore B" with
     the emoji removed and no extra spaces (pauses). It writes
     `en-only.wav`, `en-oov.wav`, `symbols.wav`, `test-sentences.wav` and
     `test-passages.wav`.
6. Uploads the signed APK and the `.wav` files as one workflow artifact (name
   ends in `-en-lexicon` and/or `-espeak-oov` when those inputs are on).
   Artifacts expire after 90 days.
7. Publishes the APK and the `.wav` files as a GitHub Release (the workflow
   has `contents: write` for this). The tag is
   `apk-<ref>-<abi>-<model_dir>[-en-lexicon][-espeak-oov]`, e.g.
   `apk-v2.0.2-arm64-v8a-matcha-icefall-zh-en-en-lexicon-espeak-oov`. The
   release notes list the inputs, the espeak-ng source (with `espeak_oov`),
   this repo's commit, the run URL and the APK's SHA-256. Running the same inputs again replaces the assets and notes
   of the existing release; its tag stays on the commit of the first build,
   so the notes are the record of which commit built the current APK.

## Signing key

The APK is signed with a key owned by this repo, not the upstream key, so an
installed official sherpa-onnx TTS engine (`com.k2fsa.sherpa.onnx.tts.engine`)
must be uninstalled before installing this APK. Later builds signed with the
same key install over it directly, as long as their version code is not lower.

Repository secrets used by the workflow:

| Secret | Content |
|---|---|
| `SIGNING_KEYSTORE_B64` | base64 of the PKCS12 keystore |
| `SIGNING_KEY_ALIAS` | key alias in the keystore |
| `SIGNING_KEYSTORE_PASSWORD` | keystore and key password |

The keystore itself is kept outside version control (`signing/`, ignored by
`.gitignore`). Back it up: losing it means the next APK cannot be installed
over the previous one.

## Install on the phone

1. Download the APK from the repo's **Releases** page (or the artifact zip
   from the workflow run).
2. Uninstall any official sherpa-onnx TTS engine APK.
3. Install `sherpa-onnx-<version>-arm64-v8a-zho-tts-engine-matcha-icefall-zh-en.apk`.
4. Android Settings → Text-to-speech output → choose the sherpa-onnx engine.
