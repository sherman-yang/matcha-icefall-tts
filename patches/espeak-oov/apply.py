#!/usr/bin/env python3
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
  - adds cmake/espeak-ng-for-piper.cmake (upstream espeak-ng, pinned to a
    commit) and cmake/piper-phonemize.cmake (as before upstream sherpa-onnx
    commit 0b3647632), includes them when TTS is enabled and links
    piper_phonemize into sherpa-onnx-core;
  - adds sherpa-onnx/csrc/espeak-oov.{h,cc} and zh-en-symbols.{h,cc};
  - offline-tts-matcha-impl.h: initializes espeak-ng when the matcha
    data_dir is set; when it is, NormalizeText first applies the symbol
    rules of zh-en-symbols.h; at the OOV branches of TokenizeFromLexiconStr
    it tries the IPA (||) lexicon, then espeak-ng, before skipping the word;
  - build-android-*.sh: turns off the piper-phonemize / espeak-ng executables
    and tests.

kotlin:
  - copies <modelDir>/espeak-ng-data from the APK assets to the app's external
    files directory (again only after the app is installed or updated) and
    passes that absolute path as dataDir;
  - removes the piper-phonemize library from the app (app/build.gradle.kts
    and TtsEngine.kt). The app uses it only when usePhonemize is true, which
    matcha-icefall-zh-en never sets; it ships its own espeak-ng, a second
    full espeak-ng-data in the APK assets and a .so for four CPU types.
    TtsEngine.phonemize() then throws instead of calling it.
"""

import os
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
    # 1. CMake: espeak-ng + piper-phonemize.
    for name in ("espeak-ng-for-piper.cmake", "piper-phonemize.cmake"):
        dst = os.path.join(root, "cmake", name)
        if os.path.exists(dst):
            sys.exit(f"{dst} already exists; is this sherpa-onnx < 2.0?")
        shutil.copyfile(os.path.join(HERE, "cmake", name), dst)

    edit(
        os.path.join(root, "CMakeLists.txt"),
        "if(SHERPA_ONNX_ENABLE_SPEAKER_DIARIZATION)\n  include(hclust-cpp)\n",
        "if(SHERPA_ONNX_ENABLE_TTS)\n"
        "  include(espeak-ng-for-piper)\n"
        "  set(ESPEAK_NG_DIR ${espeak_ng_SOURCE_DIR})\n"
        '  message(STATUS "ESPEAK_NG_DIR: ${ESPEAK_NG_DIR}")\n'
        "  include(piper-phonemize)\n"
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
        "  target_link_libraries(sherpa-onnx-core piper_phonemize)\n"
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
    edit(
        impl,
        "  int32_t max_lexicon_phrase_len_ = 1;\n};\n",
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
            + "    -DBUILD_PIPER_PHONMIZE_EXE=OFF \\\n"
            + "    -DBUILD_PIPER_PHONMIZE_TESTS=OFF \\\n"
            + "    -DBUILD_ESPEAK_NG_EXE=OFF \\\n"
            + "    -DBUILD_ESPEAK_NG_TESTS=OFF \\\n",
        )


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
        val root = context.getExternalFilesDir(null)!!.absolutePath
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


def patch_kotlin(path):
    remove_piper_phonemize(path)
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
