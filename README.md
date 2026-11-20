# matcha-icefall-tts

Builds the [sherpa-onnx](https://github.com/k2-fsa/sherpa-onnx) Android TTS
engine APK for the Chinese+English model `matcha-icefall-zh-en` with GitHub
Actions, from an upstream release tag.

## Why

The model's `lexicon.txt` has no English words. Up to sherpa-onnx v1.13.8,
English words were converted to phonemes by espeak-ng (the model ships
`espeak-ng-data/`). sherpa-onnx v2.0.0 removed espeak-ng (upstream commit
`0b3647632`, PR #4055), so the official 2.0.x APKs skip every English word.
v1.13.8 is the last release that still speaks English with this model.

## What the workflow does

`.github/workflows/build-apk.yaml` (manual trigger, **Actions → build-tts-engine-apk → Run workflow**):

1. Checks out `k2-fsa/sherpa-onnx` at the `ref` input (default `v1.13.8`).
   Upstream source is not modified; only the runner's temporary copy of
   `scripts/apk/generate-tts-apk-script.py` and
   `scripts/apk/build-apk-tts-engine.sh.in` is patched so that just one model
   (`model_dir`, default `matcha-icefall-zh-en`) and one ABI (`abi`, default
   `arm64-v8a`) are built.
2. Runs upstream's `build-apk-tts-engine.sh` with the runner's preinstalled
   Android NDK (`$ANDROID_NDK_LATEST_HOME`).
3. Fails unless the APK contains `espeak-ng-data/` and the JNI library
   references espeak.
4. Signs the APK with `zipalign` + `apksigner` from the runner's Android
   build-tools, using this repo's signing key.
5. For `matcha-icefall-zh-en`: installs the same sherpa-onnx version from PyPI,
   synthesizes a mixed Chinese+English sentence and an English-only sentence,
   and fails if the English-only audio is shorter than 1 second.
6. Uploads the signed APK and the two `.wav` files as one workflow artifact.

## Signing key

The APK is signed with a key owned by this repo, not the upstream key, so an
installed official sherpa-onnx TTS engine (`com.k2fsa.sherpa.onnx.tts.engine`)
must be uninstalled before installing this APK. Later builds signed with the
same key install over it directly.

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
