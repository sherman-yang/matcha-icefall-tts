# Contributing

Chinese or English is fine, in issues and in pull requests.

## Help without code

- Report text that is read wrongly: the exact text, what you heard, and what
  you expected.
- Say on which phone and in which app the engine works, or doesn't.

## Your first change

1. Fork the repository and create a branch.
2. Make one change. Rules for symbols are in
   `patches/espeak-oov/zh-en-symbols.cc`; sentences and a Markdown text that
   every build speaks are in `tests/`. The text that the Markdown must become is
   in `scripts/check-english-cli.py`.
3. Add a case to `tests/symbols_test.cc`. `scripts/test-symbols.sh g++` runs it
   on your computer, and GitHub runs it on every push.
4. For a change that affects the sound, in your fork run
   **Actions → build-tts-engine-apk** with `publish` off. It builds the APK and
   runs every check. It needs three repository secrets for
   signing, and a key you create yourself is enough: `SIGNING_KEYSTORE_B64`
   (base64 of a PKCS12 keystore), `SIGNING_KEY_ALIAS` and
   `SIGNING_KEYSTORE_PASSWORD`.
5. Open a pull request with the text before and after the change.

## What makes a change easy to accept

- It does one thing, and its check fails without the change.
- `README.md` and `README.zh-CN.md` say the same.
- New third-party code or data comes with its license text in `LICENSES/` and a
  line in `THIRD_PARTY_NOTICES.md`.
