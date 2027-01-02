#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
# Copyright (c) 2026 sherman-yang (matcha-icefall-tts)
# Modifies sherpa-onnx source files (Apache License 2.0) at build time; the
# modified files are listed in THIRD_PARTY_NOTICES.md. The Kotlin in
# KOTLIN_COPY is adapted from copyDataDir/copyAssets/copyFile in sherpa-onnx
# TtsEngine.kt (commit 1a9d234ab, Apache License 2.0, LICENSES/Apache-2.0.txt).
"""Patch a sherpa-onnx 2.x checkout so matcha-icefall-zh-en reads any English word.

sherpa-onnx 2.0 removed espeak-ng; its zh-en frontend drops every word that is
not in the lexicon ("OOV word skipped"). This patch adds espeak-ng back for
those words only. Words in the lexicon are looked up as before. It also
rewrites common symbols in mixed Chinese/English text into words.

Usage:
  apply.py native SHERPA_ONNX_DIR   # C++ / CMake / Android build scripts
  apply.py kotlin TTS_ENGINE_KT     # Android TTS engine app (TtsEngine.kt)

Every edit is anchored on exact upstream text and fails loudly if the anchor
is missing, so a new upstream release that moved the code stops the build
instead of producing an APK without the fallback.

native:
  - adds cmake/espeak-ng.cmake (upstream espeak-ng, pinned to a commit),
    includes it when TTS is enabled and links espeak-ng into
    sherpa-onnx-core;
  - adds sherpa-onnx/csrc/espeak-oov.{h,cc} and zh-en-symbols.{h,cc};
  - offline-tts-matcha-impl.h: initializes espeak-ng when the matcha
    data_dir is set; when it is, NormalizeText first applies the symbol
    rules of zh-en-symbols.h; at the OOV branches of TokenizeFromLexiconStr
    it tries the IPA (||) lexicon, then espeak-ng, before skipping the word;
  - build-android-*.sh: turns off the espeak-ng executable and tests;
  - cmake/kissfft.cmake and cmake/simple-sentencepiece.cmake: fetch newer
    versions than sherpa-onnx pins (KISS_FFT_COMMIT, SIMPLE_SENTENCEPIECE_COMMIT
    below) by git commit, so git verifies the content.

kotlin:
  - copies <modelDir>/espeak-ng-data from the APK assets to the app's private
    files directory (again only after the app is installed or updated), deletes
    a copy in the app's external files directory, and passes the absolute path
    as dataDir;
  - removes the piper-phonemize library from the app (app/build.gradle.kts
    and TtsEngine.kt). The app uses it only when usePhonemize is true, which
    matcha-icefall-zh-en never sets; it ships its own espeak-ng, a second
    full espeak-ng-data in the APK assets and a .so for four CPU types.
    TtsEngine.phonemize() then throws instead of calling it;
  - MainActivity.kt: shows the GPL "Appropriate Legal Notices" (copyright,
    no warranty, license, where the source and licenses are) on the main
    screen, as GPLv3 section 5(d) asks of interactive user interfaces, and a
    build label under it: version, model, weights (fp32/int8), sherpa-onnx tag
    and ONNX Runtime version, read from the environment variables
    APP_VERSION, MODEL_DIR,
    MODEL_PRECISION, SHERPA_ONNX_REF and ONNXRUNTIME_VERSION (plus "· R8"
    when SHRINK_CODE is true);
  - app/build.gradle.kts: sets versionName to APP_VERSION and versionCode to
    APP_VERSION_CODE, or leaves upstream's code if that is higher;
  - with SHRINK_CODE=true: turns on R8 for the release build
    (isMinifyEnabled, isShrinkResources) and adds keep rules for every class
    in com.k2fsa.sherpa.onnx.** (the native code looks up its classes,
    fields and callback methods by name) and for kotlin.jvm.functions.
"""

import os
import re
import shutil
import sys

HERE = os.path.dirname(os.path.abspath(__file__))


def edit(path, old, new, count=1):
    with open(path, encoding="utf-8") as f:
        s = f.read()
    n = s.count(old)
    if n != count:
        sys.exit(f"{path}: expected {count} occurrence(s) of anchor, found {n}:\n{old}")
    s = s.replace(old, new)
    with open(path, "w", encoding="utf-8") as f:
        f.write(s)


def edit_first(path, old, new, expected_total):
    with open(path, encoding="utf-8") as f:
        s = f.read()
    n = s.count(old)
    if n != expected_total:
        sys.exit(f"{path}: expected {expected_total} occurrence(s) of anchor, found {n}:\n{old}")
    s = s.replace(old, new, 1)
    with open(path, "w", encoding="utf-8") as f:
        f.write(s)


def patch_native(root):
    # 1. CMake: espeak-ng.
    dst = os.path.join(root, "cmake", "espeak-ng.cmake")
    if os.path.exists(dst):
        sys.exit(f"{dst} already exists; is this sherpa-onnx < 2.0?")
    shutil.copyfile(os.path.join(HERE, "cmake", "espeak-ng.cmake"), dst)

    edit(
        os.path.join(root, "CMakeLists.txt"),
        "if(SHERPA_ONNX_ENABLE_SPEAKER_DIARIZATION)\n  include(hclust-cpp)\n",
        "if(SHERPA_ONNX_ENABLE_TTS)\n"
        "  include(espeak-ng)\n"
        "endif()\n\n"
        "if(SHERPA_ONNX_ENABLE_SPEAKER_DIARIZATION)\n  include(hclust-cpp)\n",
    )

    csrc = os.path.join(root, "sherpa-onnx", "csrc")
    edit(
        os.path.join(csrc, "CMakeLists.txt"),
        "    offline-tts.cc\n    sentence-piece-tokenizer.cc\n",
        "    offline-tts.cc\n    espeak-oov.cc\n    zh-en-symbols.cc\n"
        "    sentence-piece-tokenizer.cc\n",
    )
    edit(
        os.path.join(csrc, "CMakeLists.txt"),
        "target_link_libraries(sherpa-onnx-core fstfar fst)\n",
        "target_link_libraries(sherpa-onnx-core fstfar fst)\n\n"
        "if(SHERPA_ONNX_ENABLE_TTS)\n"
        "  target_link_libraries(sherpa-onnx-core espeak-ng)\n"
        "endif()\n",
    )

    for name in ("espeak-oov.h", "espeak-oov.cc", "zh-en-symbols.h", "zh-en-symbols.cc"):
        shutil.copyfile(os.path.join(HERE, name), os.path.join(csrc, name))

    # 2. Matcha frontend.
    impl = os.path.join(csrc, "offline-tts-matcha-impl.h")
    edit(
        impl,
        '#include "sherpa-onnx/csrc/file-utils.h"\n',
        '#include "sherpa-onnx/csrc/espeak-oov.h"\n'
        '#include "sherpa-onnx/csrc/file-utils.h"\n',
    )
    edit(
        impl,
        '#include "sherpa-onnx/csrc/vocoder.h"\n',
        '#include "sherpa-onnx/csrc/vocoder.h"\n'
        '#include "sherpa-onnx/csrc/zh-en-symbols.h"\n',
    )
    edit(
        impl,
        "    if (!tn_list_.empty()) {\n      for (const auto &tn : tn_list_) {\n"
        "        result = tn->Normalize(result);\n",
        "    if (espeak_oov_) {\n"
        "      result = NormalizeSymbolsZhEn(result);\n"
        "      if (debug) {\n"
        "        SHERPA_ONNX_LOGE(\"After symbol rules: %s\", result.c_str());\n"
        "      }\n"
        "    }\n\n"
        "    if (!tn_list_.empty()) {\n      for (const auto &tn : tn_list_) {\n"
        "        result = tn->Normalize(result);\n",
    )
    edit(
        impl,
        "      token_str2id_ = ReadTokens(is);\n    }\n",
        "      token_str2id_ = ReadTokens(is);\n    }\n\n"
        "    if (!config.model.matcha.data_dir.empty()) {\n"
        "      espeak_oov_ = InitEspeakForOov(config.model.matcha.data_dir);\n"
        "    }\n",
        count=2,
    )
    edit(
        impl,
        "  std::vector<int64_t> ConvertPhonemeStringsToIds(\n",
        "  // English word that is not in the space-format lexicon: try the IPA\n"
        "  // (||) lexicon, then espeak-ng. Returns false if neither produced ids.\n"
        "  bool AppendEnglishOov(const std::string &word,\n"
        "                        std::vector<int64_t> *sentence_ids,\n"
        "                        bool debug) const {\n"
        "    std::vector<char32_t> phonemes;\n"
        "    auto it = lexicon_.find(NormalizeLexiconKey(word));\n"
        "    if (it != lexicon_.end()) {\n"
        "      phonemes.assign(it->second.begin(), it->second.end());\n"
        "    } else if (espeak_oov_) {\n"
        "      std::u32string s = PhonemizeEnglishWordForMatchaZhEn(word);\n"
        "      phonemes.assign(s.begin(), s.end());\n"
        "      if (debug) {\n"
        "        SHERPA_ONNX_LOGE(\"espeak-ng OOV: '%s' -> '%s'\", word.c_str(),\n"
        "                         Utf32ToUtf8(s).c_str());\n"
        "      }\n"
        "    }\n"
        "    if (phonemes.empty()) {\n"
        "      return false;\n"
        "    }\n"
        "    size_t before = sentence_ids->size();\n"
        "    auto ids_list = PiperPhonemesToIdsMatcha(token2id_, phonemes, false);\n"
        "    for (auto &ids : ids_list) {\n"
        "      sentence_ids->insert(sentence_ids->end(), ids.begin(), ids.end());\n"
        "    }\n"
        "    return sentence_ids->size() > before;\n"
        "  }\n\n"
        "  std::vector<int64_t> ConvertPhonemeStringsToIds(\n",
    )
    # The first two "OOV word skipped" sites are in TokenizeFromLexiconStr
    # (used by zh-en); the other two are in TokenizeFromLexicon (pure IPA).
    edit_first(
        impl,
        "                  SHERPA_ONNX_LOGE(\"OOV word skipped: '%s'\", part.c_str());\n",
        "                  if (!AppendEnglishOov(part, &sentence_ids, debug)) {\n"
        "                    SHERPA_ONNX_LOGE(\"OOV word skipped: '%s'\", part.c_str());\n"
        "                  }\n",
        expected_total=2,
    )
    edit_first(
        impl,
        "              SHERPA_ONNX_LOGE(\"OOV word skipped: '%s'\", words[i].c_str());\n",
        "              if (!AppendEnglishOov(words[i], &sentence_ids, debug)) {\n"
        "                SHERPA_ONNX_LOGE(\"OOV word skipped: '%s'\", words[i].c_str());\n"
        "              }\n",
        expected_total=2,
    )
    # Sentences longer than kMaxSentenceTokens ids make the acoustic model
    # fail and abort the process; split them at a space token.
    edit(
        impl,
        "        token_ids.insert(token_ids.end(), ids.begin(), ids.end());\n",
        "        auto space = token_str2id_.find(\" \");\n"
        "        int64_t space_id = space != token_str2id_.end() ? space->second : -1;\n"
        "        for (const auto &t : ids) {\n"
        "          for (auto &piece :\n"
        "               SplitLongTokenSequence(t.tokens, space_id, kMaxSentenceTokens)) {\n"
        "            token_ids.emplace_back(std::move(piece));\n"
        "          }\n"
        "        }\n",
    )
    # Text with nothing to read (only symbols or Markdown markup) gives
    # 0.1 s of silence instead of an error.
    edit(
        impl,
        "        SHERPA_ONNX_LOGE(\"No sentences after splitting\");\n        return {};\n",
        "        SHERPA_ONNX_LOGE(\"No sentences after splitting\");\n"
        "        return ShortSilence(meta_data.sample_rate);\n",
    )
    edit(
        impl,
        "      SHERPA_ONNX_LOGE(\"Failed to convert '%s' to token IDs\", text.c_str());\n"
        "#endif\n      return {};\n",
        "      SHERPA_ONNX_LOGE(\"Failed to convert '%s' to token IDs\", text.c_str());\n"
        "#endif\n      return ShortSilence(meta_data.sample_rate);\n",
    )
    edit(
        impl,
        "  int32_t max_lexicon_phrase_len_ = 1;\n};\n",
        "  static GeneratedAudio ShortSilence(int32_t sample_rate) {\n"
        "    GeneratedAudio ans;\n"
        "    ans.sample_rate = sample_rate;\n"
        "    ans.samples.resize(sample_rate / 10);\n"
        "    return ans;\n"
        "  }\n\n"
        "  static constexpr int32_t kMaxSentenceTokens = 400;\n"
        "  int32_t max_lexicon_phrase_len_ = 1;\n  bool espeak_oov_ = false;\n};\n",
    )

    # 3. Android build scripts.
    flag = "    -DSHERPA_ONNX_ENABLE_BINARY=$SHERPA_ONNX_ENABLE_BINARY \\\n"
    for name in (
        "build-android-arm64-v8a.sh",
        "build-android-armv7-eabi.sh",
        "build-android-x86-64.sh",
        "build-android-x86.sh",
    ):
        edit(
            os.path.join(root, name),
            flag,
            flag
            + "    -DBUILD_ESPEAK_NG_EXE=OFF \\\n"
            + "    -DBUILD_ESPEAK_NG_TESTS=OFF \\\n",
        )

    # 4. Newer dependencies than sherpa-onnx pins.
    upgrade_dependency(
        os.path.join(root, "cmake", "kissfft.cmake"),
        "kissfft",
        "https://github.com/mborgerding/kissfft.git",
        KISS_FFT_COMMIT,
    )
    upgrade_dependency(
        os.path.join(root, "cmake", "simple-sentencepiece.cmake"),
        "simple-sentencepiece",
        "https://github.com/pkufool/simple-sentencepiece.git",
        SIMPLE_SENTENCEPIECE_COMMIT,
    )
    knf = os.path.join(root, "cmake", "kaldi-native-fbank.cmake")
    edit(knf, "1.23.3", KALDI_NATIVE_FBANK_VERSION, count=6)
    edit(knf, "SHA256=" + KALDI_NATIVE_FBANK_PINNED_SHA256, "SHA256=" + KALDI_NATIVE_FBANK_SHA256)


# KISS FFT master, 2026-11-15 (sherpa-onnx v2.0.4 pins febd4ca, 2025-05-28).
KISS_FFT_COMMIT = "de93ec32a1bed6360d6c37a71bea4d984394bb42"
# simple-sentencepiece v0.12 (sherpa-onnx v2.0.4 pins v0.7).
SIMPLE_SENTENCEPIECE_COMMIT = "f5bbef86054f7cc266b96e1159258981437ea5de"


# kaldi-native-fbank v1.24.0, 2026-12-15 (sherpa-onnx v2.0.4 pins v1.23.3):
# caches the FFT plan, which speeds up the vocoder's inverse STFT.
KALDI_NATIVE_FBANK_VERSION = "1.24.0"
KALDI_NATIVE_FBANK_SHA256 = "ac3dd6f752a26833bbd64039ef2e96c3bbbc3499f34e97436523fac755aff6f9"
KALDI_NATIVE_FBANK_PINNED_SHA256 = "1f14b426da8701b6e14acf6c72e7517f42710d7239dc2868e6610b8fc46ae4b0"


def upgrade_dependency(cmake_file, name, git_url, commit):
    """Point a sherpa-onnx FetchContent download at a git commit instead of an archive."""
    import re

    with open(cmake_file, encoding="utf-8") as f:
        s = f.read()
    url_line = re.compile(r'^  set\(' + re.escape(name) + r'_URL  "https://[^"]+"\)\n', re.M)
    hash_line = re.compile(r'^  set\(' + re.escape(name) + r'_HASH "SHA256=[0-9a-f]{64}"\)\n', re.M)
    declare = re.compile(
        r'(FetchContent_Declare\(' + re.escape(name) + r'\n)\s+URL\n\s+\$\{' + re.escape(name)
        + r'_URL\}\n\s+URL_HASH\s+\$\{' + re.escape(name) + r'_HASH\}\n'
    )
    for pattern in (url_line, hash_line, declare):
        if len(pattern.findall(s)) != 1:
            sys.exit(f"{cmake_file}: expected one match of {pattern.pattern}")
    s = url_line.sub(f'  set({name}_URL  "{git_url}")\n', s)
    s = hash_line.sub(f'  set({name}_GIT_COMMIT "{commit}")\n', s)
    s = declare.sub(
        lambda m: m.group(1) + f"    GIT_REPOSITORY ${{{name}_URL}}\n    GIT_TAG ${{{name}_GIT_COMMIT}}\n", s
    )
    with open(cmake_file, "w", encoding="utf-8") as f:
        f.write(s)


KOTLIN_COPY = '''
    // espeak-ng fallback for English words missing from the lexicon
    // (matcha-icefall-tts build patch). espeak-ng needs a real directory, so
    // copy <modelDir>/espeak-ng-data out of the APK assets once.
    private fun espeakDataDir(context: Context): String {
        val dir = "$modelDir/espeak-ng-data"
        val files = context.assets.list(dir)
        if (files == null || files.isEmpty()) {
            return ""
        }
        context.getExternalFilesDir(null)?.let { File(it, dir).deleteRecursively() }
        val root = context.filesDir.absolutePath
        val target = File("$root/$dir")
        val installed = context.packageManager
            .getPackageInfo(context.packageName, 0).lastUpdateTime
        val marker = File(target, ".copied-$installed")
        if (!marker.exists()) {
            target.deleteRecursively()
            copyAssetDir(context, dir, root)
            marker.createNewFile()
        }
        Log.i(TAG, "espeak-ng data dir: ${target.absolutePath}")
        return target.absolutePath
    }

    private fun copyAssetDir(context: Context, path: String, root: String) {
        val children = context.assets.list(path) ?: return
        if (children.isEmpty()) {
            context.assets.open(path).use { input ->
                FileOutputStream("$root/$path").use { output -> input.copyTo(output) }
            }
            return
        }
        File("$root/$path").mkdirs()
        for (child in children) {
            copyAssetDir(context, "$path/$child", root)
        }
    }

'''


PIPER_DEPENDENCY = (
    "    // piper-phonemize provides the text frontend for models without a lexicon\n"
    '    implementation("com.github.csukuangfj.piper-phonemize:piper-phonemize:v1.6.1")\n'
)

PIPER_PHONEMIZE_BODY = (
    '        Log.i(TAG, "Phonemizer language: $voice")\n'
    "        val result = piperPhonemizeText(text, voice)\n"
    '            ?: throw RuntimeException("Failed to phonemize the text")\n'
    "        try {\n"
    "            return Array(result.numSentences) { i -> result.getPhonemes(i) }\n"
    "        } finally {\n"
    "            result.close()\n"
    "        }\n"
)


def remove_piper_phonemize(tts_engine_kt):
    # app/src/main/java/com/k2fsa/sherpa/onnx/tts/engine/TtsEngine.kt -> app/
    path = os.path.abspath(tts_engine_kt)
    marker = os.sep + os.path.join("src", "main", "java") + os.sep
    if marker not in path:
        sys.exit(f"{path}: not under src/main/java; cannot find app/build.gradle.kts")
    app_dir = path.split(marker)[0]
    edit(os.path.join(app_dir, "build.gradle.kts"), PIPER_DEPENDENCY, "")

    edit(path, "import com.github.csukuangfj.piper.phonemize.piperPhonemizeInitialize\n", "")
    edit(path, "import com.github.csukuangfj.piper.phonemize.piperPhonemizeText\n", "")
    edit(
        path,
        "        if (usePhonemize) {\n"
        "            // The espeak-ng-data embedded in piper-phonemize only feeds the\n"
        "            // phonemizer; sherpa-onnx itself does not use espeak-ng anymore.\n"
        "            piperPhonemizeInitialize(context)\n"
        "        }\n",
        "",
    )
    edit(
        path,
        PIPER_PHONEMIZE_BODY,
        '        throw UnsupportedOperationException(\n'
        '            "piper-phonemize is not included in this build (matcha-icefall-tts)")\n',
    )


LEGAL_NOTICE_ANCHOR = "                            Column(modifier = Modifier.padding(16.dp)) {\n"

LEGAL_NOTICE = (
    "                                Text(\n"
    '                                    "© 2026 sherman-yang and the authors listed in THIRD_PARTY_NOTICES.md. " +\n'
    '                                        "This build is free software under GPL-3.0-or-later and comes with " +\n'
    '                                        "NO WARRANTY. Source and licenses: " +\n'
    '                                        "https://github.com/sherman-yang/matcha-icefall-tts",\n'
    "                                    style = MaterialTheme.typography.bodySmall,\n"
    "                                )\n"
)


def shrink_code():
    v = os.environ.get("SHRINK_CODE", "false")
    if v not in ("true", "false"):
        sys.exit(f"SHRINK_CODE must be true or false, not {v!r}")
    return v == "true"


MINIFY_OFF = "            isMinifyEnabled = false\n"
MINIFY_ON = "            isMinifyEnabled = true\n            isShrinkResources = true\n"
KEEP_RULES = """
# matcha-icefall-tts: libsherpa-onnx-jni.so finds these classes, their fields
# and the generation callback's invoke method by name, so R8 must not rename
# or remove them.
-keep class com.k2fsa.sherpa.onnx.** { *; }
-keep class kotlin.jvm.functions.** { *; }
-keepclassmembers class * implements kotlin.jvm.functions.Function1 {
    *** invoke(...);
}
"""


def enable_r8(app_dir):
    edit(os.path.join(app_dir, "build.gradle.kts"), MINIFY_OFF, MINIFY_ON)
    rules = os.path.join(app_dir, "proguard-rules.pro")
    with open(rules, "a", encoding="utf-8") as f:
        f.write(KEEP_RULES)


BUILD_LABEL_VARS = (
    "APP_VERSION", "APP_VERSION_CODE", "MODEL_DIR", "MODEL_PRECISION", "SHERPA_ONNX_REF", "ONNXRUNTIME_VERSION",
)


def build_label():
    missing = [v for v in BUILD_LABEL_VARS if not os.environ.get(v)]
    if missing:
        sys.exit(f"build label: environment variable(s) not set: {', '.join(missing)}")
    e = {v: os.environ[v] for v in BUILD_LABEL_VARS}
    label = (
        f"Version {e['APP_VERSION']} · Model: {e['MODEL_DIR']} · {e['MODEL_PRECISION']} · "
        f"sherpa-onnx {e['SHERPA_ONNX_REF']} · ONNX Runtime {e['ONNXRUNTIME_VERSION']}"
    )
    if shrink_code():
        label += " · R8"
    # Kotlin string literal: escape backslashes, quotes and template dollars.
    label = label.replace("\\", "\\\\").replace('"', '\\"').replace("$", "\\$")
    return (
        "                                Text(\n"
        f'                                    "{label}",\n'
        "                                    style = MaterialTheme.typography.bodySmall,\n"
        "                                )\n"
    )


def set_version(app_dir):
    """Give the app this project's version; its code never gets lower than upstream's."""
    path = os.path.join(app_dir, "build.gradle.kts")
    with open(path, encoding="utf-8") as f:
        s = f.read()
    code = re.search(r"^( *versionCode = )(\d+)$", s, re.M)
    name = re.search(r'^( *versionName = )"[^"]*"$', s, re.M)
    if not code or not name:
        sys.exit(f"{path}: versionCode or versionName not found")
    new_code = max(int(code.group(2)), int(os.environ["APP_VERSION_CODE"]))
    edit(path, code.group(0), f"{code.group(1)}{new_code}")
    edit(path, name.group(0), f'{name.group(1)}"{os.environ["APP_VERSION"]}"')


def add_legal_notice(tts_engine_kt):
    main_activity = os.path.join(os.path.dirname(os.path.abspath(tts_engine_kt)), "MainActivity.kt")
    edit(main_activity, LEGAL_NOTICE_ANCHOR, LEGAL_NOTICE_ANCHOR + LEGAL_NOTICE + build_label())


def patch_kotlin(path):
    add_legal_notice(path)  # first: fails before any edit if the label variables are missing
    remove_piper_phonemize(path)
    app_dir = os.path.abspath(path).split(os.sep + os.path.join("src", "main", "java") + os.sep)[0]
    set_version(app_dir)
    if shrink_code():
        enable_r8(app_dir)
    edit(
        path,
        "import android.util.Log\n",
        "import android.util.Log\nimport java.io.File\nimport java.io.FileOutputStream\n",
    )
    edit(path, "            dataDir = \"\",\n", "            dataDir = espeakDataDir(context),\n")
    edit(path, "    fun phonemize(text: String)", KOTLIN_COPY.lstrip("\n") + "    fun phonemize(text: String)")


def main():
    if len(sys.argv) != 3 or sys.argv[1] not in ("native", "kotlin"):
        sys.exit(__doc__)
    if sys.argv[1] == "native":
        patch_native(sys.argv[2])
    else:
        patch_kotlin(sys.argv[2])
    print(f"espeak-oov patch applied: {sys.argv[1]} {sys.argv[2]}")


if __name__ == "__main__":
    main()
