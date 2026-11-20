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

Two ways to get English back, both supported by the workflow:

| Build | English comes from | Words not covered |
|---|---|---|
| `ref=v1.13.8`, `english_lexicon=false` | espeak-ng, built into v1.13.8 | none: espeak reads any spelling |
| `ref=v2.0.2` (or later), `english_lexicon=true` | upstream `lexicon-en-us.txt`, converted and merged into the model's `lexicon.txt` | skipped (names, rare words, typos, hyphenated words without their own entry) |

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

## What the workflow does

`.github/workflows/build-apk.yaml` (manual trigger, **Actions → build-tts-engine-apk → Run workflow**).
Inputs: `ref` (default `v1.13.8`), `model_dir` (default `matcha-icefall-zh-en`),
`abi` (default `arm64-v8a`), `english_lexicon` (default `false`).

1. Checks out this repo and `k2-fsa/sherpa-onnx` at `ref`. Upstream source is
   not modified; only the runner's temporary copy of
   `scripts/apk/generate-tts-apk-script.py` and
   `scripts/apk/build-apk-tts-engine.sh.in` is patched so that just one model
   and one ABI are built, and, with `english_lexicon`, so that
   `scripts/add-english-lexicon.py` runs on the model right after it is
   unpacked into the APK assets.
2. Runs upstream's `build-apk-tts-engine.sh` with the runner's preinstalled
   Android NDK (`$ANDROID_NDK_LATEST_HOME`).
3. Checks the APK: with `english_lexicon`, that `assets/<model>/lexicon.txt`
   has English (`||`) entries; otherwise, that it contains `espeak-ng-data/`
   and the JNI library references espeak.
4. Signs the APK with `zipalign` + `apksigner` from the runner's Android
   build-tools, using this repo's signing key.
5. For `matcha-icefall-zh-en`: installs the same sherpa-onnx version from PyPI,
   runs `scripts/check-english.py` on a mixed Chinese+English sentence and an
   English-only sentence, prints how many `OOV word skipped` lines sherpa-onnx
   logged, and fails if the English-only audio is shorter than 1 second.
6. Uploads the signed APK and the two `.wav` files as one workflow artifact
   (name ends in `-en-lexicon` when `english_lexicon` is on).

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

1. Download the artifact from the finished workflow run and unzip it.
2. Uninstall any official sherpa-onnx TTS engine APK.
3. Install `sherpa-onnx-<version>-arm64-v8a-zho-tts-engine-matcha-icefall-zh-en.apk`.
4. Android Settings → Text-to-speech output → choose the sherpa-onnx engine.
