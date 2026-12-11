# matcha-icefall-tts

English: [README.md](README.md)

用 GitHub Actions 从上游发布标签编译 [sherpa-onnx](https://github.com/k2-fsa/sherpa-onnx)
的 Android TTS 引擎 APK,模型为中英文模型 `matcha-icefall-zh-en`,让它既读中文也读英文。

## 为什么需要

模型的 `lexicon.txt` 里没有英文词。sherpa-onnx v1.13.8 及之前,英文词由 espeak-ng
转成音素(模型自带 `espeak-ng-data/`)。sherpa-onnx v2.0.0 删除了 espeak-ng(上游提交
`0b3647632`,PR #4055),官方 2.x APK 只加载模型自己的词典,所以所有英文词都被跳过。

恢复英文的几种方式,workflow 都支持:

| 构建参数 | 英文来源 | 不在覆盖范围内的词 |
|---|---|---|
| **`ref=v2.0.4`、`espeak_oov=true`、`english_lexicon=false`(推荐)** | espeak-ng(以补丁方式加回,固定在上游最新提交)处理所有英文词 | 无:espeak 能读任何拼写 |
| `ref=v1.13.8` | v1.13.8 自带的 espeak-ng | 无 |
| `ref=v2.0.x`、`english_lexicon=true` | 上游 `lexicon-en-us.txt`,转换后合并进模型的 `lexicon.txt` | 跳过(人名、生僻词、拼写错误、没有单独条目的连字符词) |
| `ref=v2.0.x`、`english_lexicon=true`、`espeak_oov=true` | 先查词典;词典里没有的交给 espeak-ng | 无 |

推荐构建不带英文词典的原因(在 macOS 上用打过补丁的 v2.0.4 命令行程序实测,2026-12-10):

- 对 `lexicon-en-us.txt` 里有的词,词典和 espeak-ng 给模型的音素完全相同:2,600 个词
  (600 个高频词、2,000 个随机词)全部一致。这个词典显然就是用同一个 espeak-ng 生成的。
- 合并词典会把峰值内存从约 270 MB 提高到 349 MB,每次加载多 0.3–0.4 秒;espeak-ng
  本身只多 1–3 MB。
- 这个词典对应旧版 espeak-ng 分支;换成最新 espeak-ng 后,词典里 "or" 类的词
  (record、performance 等)会和 espeak 的输出不一致。

## sherpa-onnx 2.x 的英文词典

`scripts/add-english-lexicon.py ZH_LEXICON TOKENS EN_LEXICON` 把英文条目追加到模型的词典:

- 来源:上游发布资产 `tts-models/lexicon-en-us.txt`(`word || p1 p2 …`,原始 espeak IPA)。
- 2.0 之前,sherpa-onnx 用一张固定的替换表改写这个模型的 espeak IPA
  (`sherpa-onnx/csrc/matcha-tts-lexicon.cc` 里的 `kReplacements`,上游 PR #2853:
  `eɪ→A`、`aɪ→I`、`ɔɪ→Y`、`oʊ/əʊ→O`、`aʊ→W`、`tʃ→ʧ`、`dʒ→ʤ`、`ɝ→ɜɹ`、`ɚ→əɹ`、
  删除 `ː`、`g→ɡ`、`r→ɹ`、`e→ɛ`)。2.x 不再这样做,所以脚本按相同顺序套用同一张表,
  然后只保留 `tokens.txt` 里有的字符(`̩`、`ɬ`、`̧` 被丢弃,和 2.0 之前一样)。
- 多词条目跳过:词典格式无法表示词与词之间的空格符,而 2.0 之前也是一个词一个词转换。
- 条目写进同一个 `lexicon.txt` 而不是另一个文件,因为 sherpa-onnx 只保留最后加载的
  词典文件的最长词组长度。
- 同一个文件上运行第二次,脚本会拒绝执行。

查词不区分大小写,所以 `US` 和 `us` 读音相同。

## 用 espeak-ng 读词典外的词(sherpa-onnx 2.x)

`patches/espeak-oov/apply.py` 给 runner 上的 sherpa-onnx 2.x 副本打补丁,让 matcha
中英文前端把词典里没有的英文词交给 espeak-ng,而不是跳过,并且改写常见符号:

- `apply.py native SHERPA_ONNX_DIR`:
  - 加入 `cmake/espeak-ng.cmake`(副本在 `patches/espeak-oov/cmake/`),启用 TTS 时引入它,
    并把 `espeak-ng` 链接进 `sherpa-onnx-core`;
  - 加入 `sherpa-onnx/csrc/espeak-oov.{h,cc}`:用 matcha 的 `data_dir` 初始化 espeak-ng,
    直接调用 espeak-ng 库一次转换一个词(`espeak_TextToPhonemesWithTerminator`,`en-us`
    语音,IPA 输出;去掉 `(lang)` 标记,按分句类型补上标点,不做 NFD 分解,所以 `ç`
    保持为模型里的 `ç` 音素),并套用和 `scripts/add-english-lexicon.py` 相同的替换表;
  - 加入 `sherpa-onnx/csrc/zh-en-symbols.{h,cc}`(中文符号规则,见下文);
  - `offline-tts-matcha-impl.h`:设置了 `data_dir` 时初始化 espeak-ng,并在
    `NormalizeText` 开头(规则 FST 之前)套用符号规则;在 `TokenizeFromLexiconStr`
    的两处 "OOV word skipped" 分支,先查 IPA(`||`)词典(这样连字符词拆开后也能找到
    英文条目),再交给 espeak-ng,最后才跳过;
  - `build-android-*.sh`:关闭 espeak-ng 的可执行程序和测试。
- `apply.py kotlin TtsEngine.kt`:
  - 把 `<modelDir>/espeak-ng-data` 从 APK 资源拷到 App 的外部文件目录(只在安装或
    更新后拷贝一次),并把这个绝对路径作为 `dataDir` 传入;
  - 从 `app/build.gradle.kts` 和 `TtsEngine.kt` 中去掉 piper-phonemize 库
    (`com.github.csukuangfj.piper-phonemize`)。上游 App 只在 `usePhonemize` 为真时
    使用它,而 matcha-icefall-zh-en 从不打开这个开关;它带来自己的一份 espeak-ng、APK
    资源里第二份完整的 `espeak-ng-data`,以及四种 CPU 架构的 `libpiper-phonemize-jni.so`
    (在 2.0.2 的 APK 里:两份 espeak-ng-data 共 17.1 MB,`.so` 约 3.5 MB)。
    `TtsEngine.phonemize()` 现在会抛出 `UnsupportedOperationException`。

### 版本

| 组件 | 版本 | 原因 |
|---|---|---|
| espeak-ng | 上游 `espeak-ng/espeak-ng` master `5790a03`(2026-12-10),在 `patches/espeak-oov/cmake/espeak-ng.cmake` 中按 git 提交固定(用 `git fetch --depth 1` 拉取,用 `git rev-parse HEAD` 核对;GitHub 为某个提交现场生成的 zip 在不同地方并不逐字节相同,所以无法固定它的 SHA-256) | 最新版。和 sherpa-onnx 1.x 用的分支(`csukuangfj/espeak-ng` `ed530aa`,基于 `rhasspy/espeak-ng`,2023-05-20 从上游分出)相比,2,000 个随机词里有 66 个变化,全部是 `oɹ` → `ɔɹ`(record、performance、California);模型的英文音素集(gruut en-us)有 `ɔ`,没有单独的 `o`。 |
| espeak-ng-data | 由 `scripts/build-espeak-ng-data.sh` 从固定的 espeak-ng 编译,只含英文 | 库和编译出来的数据必须匹配,所以替换掉模型自带的 `espeak-ng-data`(来自旧分支)。 |

`scripts/build-espeak-ng-data.sh OUT_DIR` 从 CMake 文件读取仓库和提交号,拉取并核对该提交,
编译 espeak-ng,然后拷出 `en-us` 语音需要的 7 个文件:`phontab`、`phonindex`、`phondata`、
`intonations`、`en_dict`、`lang/gmw/en`、`lang/gmw/en-US`(0.9 MB,全部语言是 30.2 MB)。
中文由模型自己的词典读出,不需要其他语言的数据;裁剪后的数据在 2,000 个词、20 个句子
和 6 个段落上的输出与完整数据完全相同。

### 中文符号规则

`NormalizeSymbolsZhEn`(在 `zh-en-symbols.cc` 中)在规则 FST 之前按以下顺序执行:

| 输入 | 变成 | 然后读作 |
|---|---|---|
| emoji、象形符号、国旗、装饰符号(★ ✓)、变体选择符 | 删除 | — |
| 邮箱 `a@b.com` | `A at B dot com`(`_` underscore、`-` dash、`+` plus) | 英文 |
| `https://x.io/a_b`、`www.…` | `X dot I O slash A underscore B`(去掉协议头;`:` colon) | 英文 |
| `¥100`、`￥100` | `100元` | 一百元 |
| 其他 `¥` / `￥` | `元` | 元 |
| `50%`、`50％` | `百分之50` | 百分之五十 |
| `℃`、`℉` | `摄氏度`、`华氏度` | — |
| 连续空格;中文标点或句末标点旁的空格 | 一个空格;删除 | (不增加停顿) |

在邮箱和网址里,一到两个字母的部分(`a`、`io`、`cn`、`ca`、`uk`、`ai`)和 `edu`
逐个字母读;更长的部分(`com`、`net`、`org`、`gov`、人名)当作单词读。没有
`http(s)://` 或 `www.` 的裸域名(例如 `x.io`)不当作网址处理。

其他符号仍交给 espeak-ng,按英文单词读(`#` hash、`©` copyright、`→` right arrow)。
单个字母读字母名,包括英文冠词 "a"。

每一处修改都以上游的原文为锚点;锚点找不到时构建会停止,所以如果上游新版本移动了代码,
构建会直接失败,而不会编出一个没有这个功能的 APK。

espeak-ng 是 GPL-3.0。用 `espeak_oov` 编出的 APK 含有 GPL 代码,个人使用没有问题;
分发给他人则要遵守 GPL。

## workflow 做了什么

`.github/workflows/build-apk.yaml`(手动触发:**Actions → build-tts-engine-apk → Run workflow**)。
输入参数:`ref`(默认 `v1.13.8`)、`model_dir`(默认 `matcha-icefall-zh-en`)、
`abi`(默认 `arm64-v8a`)、`english_lexicon`(默认 `false`)、`espeak_oov`(默认 `false`)。

1. 检出本仓库,以及 `k2-fsa/sherpa-onnx` 的 `ref`。上游源码不被修改;只修改 runner 上
   `scripts/apk/generate-tts-apk-script.py` 和 `scripts/apk/build-apk-tts-engine.sh.in`
   的临时副本,使其只编译一个模型和一种 ABI;开启 `english_lexicon` 时,在模型解压到
   APK 资源后立即运行 `scripts/add-english-lexicon.py`。开启 `espeak_oov` 时,编译前对
   原生代码打上 `patches/espeak-oov`,由 `scripts/build-espeak-ng-data.sh` 编出只含英文的
   `espeak-ng-data` 替换 APK 资源里模型自带的那份,并在编译脚本自己的 `git checkout .`
   之后修改 `TtsEngine.kt`。
2. 用 runner 预装的 Android NDK(`$ANDROID_NDK_LATEST_HOME`)运行上游的
   `build-apk-tts-engine.sh`。
3. 检查 APK:开启 `english_lexicon` 时,检查 `assets/<model>/lexicon.txt` 含有英文
   (`||`)条目;开启 `espeak_oov` 或未开启 `english_lexicon` 时,检查含有
   `espeak-ng-data/` 且 JNI 库引用了 espeak;开启 `espeak_oov` 时,检查数据是只含英文的
   那一套(有 `en_dict`、没有 `cmn_dict`),并且不再有 `libpiper-phonemize-jni.so` 和顶层的
   `assets/espeak-ng-data/`。
4. 用 runner 的 Android build-tools 里的 `zipalign` + `apksigner`,以本仓库的密钥签名 APK。
5. 对 `matcha-icefall-zh-en`:
   - 未开启 `espeak_oov`:从 PyPI 安装相同版本的 sherpa-onnx,用 `scripts/check-english.py`
     读一句中英混合句和一句纯英文句,打印 sherpa-onnx 记录的 `OOV word skipped` 行数;
     纯英文句的音频短于 1 秒则失败;
   - 开启 `espeak_oov`(PyPI 的包没有这个补丁):用打过补丁的源码以动态库方式为 Linux
     编译 `sherpa-onnx-offline-tts`,和 APK 一致(`libonnxruntime.so` 独立;全静态的
     x86_64 版本曾出现 `free(): invalid pointer` 崩溃),并用只含英文的 `espeak-ng-data`
     运行 `scripts/check-english-cli.py`。它会读一句纯英文句、一句词典外单词句
     (`ChatGPT`、`Kubernetes` 等)、一句符号句,以及 `tests/zh-en-sentences.txt`
     (20 句中英混合句)和 `tests/zh-en-passages.txt`(6 段长段落)的每一行。只要有含英文
     字母的词被跳过、纯英文句的音频短于 1 秒,或者符号句没有读成 一百元、百分之五十、
     二十五摄氏度、"A at B dot com" 和 "X dot I O slash A underscore B"(emoji 已删除、
     没有多余空格造成的停顿),就判失败。它会输出 `en-only.wav`、`en-oov.wav`、
     `symbols.wav`、`test-sentences.wav` 和 `test-passages.wav`。
6. 把签名后的 APK 和 `.wav` 文件作为一个 workflow artifact 上传(开启相应参数时,名字以
   `-en-lexicon` 和/或 `-espeak-oov` 结尾)。artifact 90 天后过期。
7. 把 APK 和 `.wav` 文件发布成 GitHub Release(为此 workflow 有 `contents: write` 权限)。
   tag 为 `apk-<ref>-<abi>-<model_dir>[-en-lexicon][-espeak-oov]`,例如
   `apk-v2.0.4-arm64-v8a-matcha-icefall-zh-en-espeak-oov`。发布说明列出输入参数、
   espeak-ng 来源(开启 `espeak_oov` 时)、本仓库的提交、运行页面链接和 APK 的 SHA-256。
   用相同参数再跑一次,会替换已有 Release 的文件和说明;tag 仍指向第一次构建时的提交,
   所以以发布说明里写的提交为准。

## 签名密钥

APK 用本仓库自己的密钥签名,而不是上游的密钥,所以安装前必须先卸载已安装的官方
sherpa-onnx TTS 引擎(`com.k2fsa.sherpa.onnx.tts.engine`)。之后用同一把密钥签名的构建
可以直接覆盖安装,只要 versionCode 不低于已安装的版本。

workflow 使用的仓库 Secrets:

| Secret | 内容 |
|---|---|
| `SIGNING_KEYSTORE_B64` | PKCS12 keystore 的 base64 |
| `SIGNING_KEY_ALIAS` | keystore 中密钥的别名 |
| `SIGNING_KEYSTORE_PASSWORD` | keystore 和密钥的密码 |

keystore 本身不纳入版本控制(`signing/`,已在 `.gitignore` 中忽略)。请备份:一旦丢失,
下一个 APK 就无法覆盖安装上一个。

## 在手机上安装

1. 从本仓库的 **Releases** 页面下载 APK(或从 workflow 运行页面下载 artifact zip)。
2. 卸载已安装的官方 sherpa-onnx TTS 引擎 APK。
3. 安装 `sherpa-onnx-<版本>-arm64-v8a-zho-tts-engine-matcha-icefall-zh-en.apk`。
4. Android 设置 → 文字转语音输出 → 选择 sherpa-onnx 引擎。
