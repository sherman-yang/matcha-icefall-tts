# matcha-icefall-tts

[![最新版本](https://img.shields.io/github/v/release/sherman-yang/matcha-icefall-tts?label=APK)](https://github.com/sherman-yang/matcha-icefall-tts/releases/latest)
[![许可证: GPL v3+](https://img.shields.io/badge/license-GPL--3.0--or--later-blue)](LICENSE)

[English](README.md) | **中文**

matcha-icefall-tts 是一个安卓离线语音合成(TTS)引擎,用同一个声音朗读**中英文混合**的文本。
安装 APK,在系统设置里选中它,使用系统语音输出的应用就能用它朗读。这个应用没有联网权限。

它基于 [sherpa-onnx](https://github.com/k2-fsa/sherpa-onnx) 和 `matcha-icefall-zh-en` 模型构建。
从 sherpa-onnx v2.0.0 起,该模型的官方 APK 会跳过所有英文单词,因为 espeak-ng 被移除了
([上游 PR #4055](https://github.com/k2-fsa/sherpa-onnx/pull/4055))。这个版本把 espeak-ng 加了回来,
所以英文单词会被读出来。

![输入夹着 ChatGPT、Kubernetes 等英文单词的中文,同一个声音离线读出全部内容](docs/social-preview.png)

**下载:** [最新 APK](https://github.com/sherman-yang/matcha-icefall-tts/releases/latest)(arm64-v8a,Android 5.0 或更高版本;v2.0.4 推荐的
int8 版为 53 MB)

## 什么时候适合用

- 你要听的中文文章、聊天或电子书里夹着英文名字和术语。
- 你想在没有网络、没有云端账号的情况下朗读。
- 你用过这个模型的 sherpa-onnx APK,升级到 2.0 之后英文不出声了。

如果你需要多个声音、中英文以外的语言、iOS,或者手机是 32 位处理器,请选别的方案。

## 功能

- 🗣️ **任何英文单词都能读**,包括人名和新词(ChatGPT、Kubernetes),使用最新版 espeak-ng。
- 🀄 **中文数字、日期和电话号码**由模型自带的规则 FST 处理(`100` → 一百)。
- 🔣 **符号读得合理**:`¥100` → 一百元,`¥3.5亿` → 3.5亿元,`50%` → 百分之五十,`25℃` 和 `25°C` → 二十五度,
  `77℉` 和 `77°F` → 七十七华氏度,`a@b.com` → "A at B dot com";emoji、隐形字符(邮件预览的填充字符)
  和 Markdown 标记(`#`、`**`、`|`、链接地址)跳过不读。
- 🛡️ **不会被怪文字弄崩溃**:超过 400 个音素 ID 的句子(包括超长单词)在词边界拆开,
  没有可读内容的文字返回 0.1 秒静音而不是报错;行内 Markdown 规则只处理 4 KB 以内的行,
  特意构造的超长行不会卡住引擎。符号规则或英文数据出错时,其余内容照样会读。
- ⚡ **流式播放**:读完第一句就开始出声,不用等整段合成完。
- 🪶 **精简**:espeak-ng 数据只保留英文(0.9 MB,全部语言是 30.2 MB),去掉了用不到的库,
  App 代码用 R8 压缩(17.4 → 2.7 MB),峰值内存比带英文词典的版本少约 79 MB(在 macOS 上实测)。
  int8 版的模型比 fp32 小 60%、快 36%,峰值内存少 35%(macOS,6 段测试段落),试听听不出区别。
- ✅ **每次构建都有测试**:20 句中英混合句、6 段长段落、一句符号句、一封带隐形填充字符的邮件、
  一个超长单词、几行 Markdown 和一行 40,000 字节的未闭合链接(15 秒内)全部通过,才会发布 Release。

## 安装

1. 从[最新版本](https://github.com/sherman-yang/matcha-icefall-tts/releases/latest)下载 APK
   (arm64-v8a,Android 5.0 或更高)。里面有两个:文件名以 `-int8` 结尾的那个(推荐:
   大小约一半,更快,更省内存),以及保持原始模型精度的 fp32 版。两个只能装一个。
2. 如果装了官方的 sherpa-onnx TTS 引擎,先卸载它:签名密钥不同。本仓库以后发布的版本
   可以互相直接覆盖安装。
3. **设置 → 文字转语音输出** → 选择 sherpa-onnx 引擎。

第一次启动时,引擎会把 espeak-ng 数据(7 个文件)拷到应用的私有存储;只有更新之后才会再拷一次。

## 常见问题

### 为什么 sherpa-onnx 的 TTS 引擎会跳过英文单词?

sherpa-onnx v2.0.0 移除了 espeak-ng,而 `matcha-icefall-zh-en` 模型自带的词表里没有英文。于是每个
英文单词都会被记为 `OOV word skipped`,不发声。matcha-icefall-tts 专门为这些词把 espeak-ng
加了回来。

### 可以离线使用吗?

matcha-icefall-tts 完全不需要网络:模型、声码器和英文数据都在 APK 里。应用没有联网权限,无法把你的文本
发送到任何地方。

### 应该装 int8 还是 fp32 的 APK?

装 int8,也就是文件名以 `-int8.apk` 结尾的那个。v2.0.4 的 int8 版是 53 MB,fp32 版是 131 MB,试听
没有听出差别。fp32 使用原始模型文件。两者只能装一个。

### 为什么有的应用提示不支持英文?

引擎向安卓声明的语言是中文,并朗读其中夹带的英文单词。如果某个应用向系统请求英文语音,得到的回答是
不支持。请在那个应用里选择中文。

### 可以用在商业产品里吗?

代码采用 GPL-3.0 或更高版本,包含它的产品必须遵守 GPL。模型以 Apache-2.0 发布,但训练数据可能包含
仅限非商业用途的数据集。请先询问模型作者;详见
[THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md#training-data-of-the-model)。

## 限制

- 只有一个声音,音频为 16 kHz,只支持中文和美式英语。
- Release 里是 arm64-v8a 的 APK。其他 CPU 类型可以用工作流自己构建。
- 英文发音来自 espeak-ng 的规则,少见的名字可能读得不准。
- 更新需要下载 APK:没有应用商店页面,也不会自动更新。
- 应用会把朗读的文本写进安卓系统日志,上游应用也是这样。其他普通应用读不到这份日志,但错误报告里会
  包含它。

## 改成你自己的版本

fork 这个仓库,就能改变读什么、怎么读:

- **符号和单位:** [`zh-en-symbols.cc`](patches/espeak-oov/zh-en-symbols.cc) 把 `50%`、`25℃` 变成
  文字,可以在那里加自己的规则。
- **测试句子:** 每次构建都会朗读 [`tests/zh-en-sentences.txt`](tests/zh-en-sentences.txt),可以加上
  你所在领域的句子。
- **CPU 类型和 sherpa-onnx 版本:** 下面工作流的输入参数。

## 工作原理

```
文字 ─► 符号规则 ─► 中文数字/日期规则 ─┬► 中文词典(拼音)
                                      └► espeak-ng(英文,en-us)
     ─► matcha 声学模型 ─► vocos 声码器 ─► 音频
```

workflow 按发布标签检出上游 sherpa-onnx,把 [`patches/espeak-oov`](patches/espeak-oov)
打到构建用的副本上,只编译一个模型、一种 CPU 架构的 APK,签名、测试,然后发布成 GitHub Release。
本仓库不保存也不修改上游源码。

| 组件 | 版本 |
|---|---|
| sherpa-onnx | `v2.0.4`(其他标签可能需要更新补丁,否则构建会报错停止) |
| espeak-ng | 上游 master `fe4ad0a`(2026-12-15),按 git 提交固定 |
| ONNX Runtime | `1.32.0`(workflow 参数 `onnxruntime_version`;sherpa-onnx v2.0.4 固定的是 1.28.2) |
| KISS FFT | master `de93ec3`(2026-11-15),按 git 提交固定(sherpa-onnx 固定的是 `febd4ca`) |
| simple-sentencepiece | `v0.12`,按 git 提交固定(sherpa-onnx 固定的是 v0.7) |
| kaldi-native-fbank | `v1.24.0`(sherpa-onnx 固定的是 v1.23.3) |
| 模型 | `matcha-icefall-zh-en`,配 `vocos-16khz-univ.onnx` 声码器 |

**fp32 还是 int8。** 每次构建出两个 APK。int8 版把两个模型的权重量化成 8 位;在 Mac 上用 6 段测试段落实测,
模型文件小 60%(124 → 49 MB),速度快 36%,内存峰值少 35%,试听听不出区别。两个 APK 包名相同,
装一个会覆盖另一个。

## 自己编译

1. fork 本仓库,添加三个签名用的 Secrets(见[签名密钥](#签名密钥))。
2. **Actions → build-tts-engine-apk → Run workflow**,参数如下:

| 参数 | 推荐值 | 含义 |
|---|---|---|
| `ref` | `v2.0.4` | sherpa-onnx 发布标签 |
| `model_dir` | `matcha-icefall-zh-en` | TTS 模型 |
| `abi` | `arm64-v8a` | CPU 架构 |
| `espeak_oov` | `true` | 把 espeak-ng 加回来读英文 |
| `english_lexicon` | `false` | 另外合并上游的英文词典(更占内存,读音相同) |
| `model_precision` | `both` | `fp32`(原始模型文件)、`int8`(两个模型都用 [`scripts/quantize-int8.py`](scripts/quantize-int8.py) 量化),或 `both`(两个任务并行) |
| `onnxruntime_version` | `1.32.0` | APK 和 Linux 测试版本用的 ONNX Runtime([csukuangfj/onnxruntime-libs](https://github.com/csukuangfj/onnxruntime-libs/releases) 的发布版本);workflow 会自己解压 Android 压缩包,两种目录结构(1.31.0 和 1.32.0)都支持 |
| `shrink_code` | `true` | 为 App 打开 R8 代码和资源压缩;保留规则保护 C++ 引擎按名字查找的每个类,APK 代码里缺了任何一个,构建就失败 |
| `publish` | `true` | 发布 GitHub Release;`false` 时 APK 只留在运行页面的 artifacts 里,例如用于测试编译 |

如果启动时已有一次运行在进行,新的运行会等它完成。APK 和测试音频会出现在运行页面的 artifacts 里。构建任务只能读取仓库,也接触不到签名密钥:所有构建任务都
通过后,由单独的签名任务给 APK 签名,最后的发布任务把它们放进同一个
GitHub Release,tag 为 `apk-<ref>-<abi>-<model_dir>[-en-lexicon][-espeak-oov]`:int8 版 APK 的文件名
以 `-int8` 结尾,测试音频以 `-fp32` 或 `-int8` 结尾。

## 签名密钥

APK 用本仓库自己的密钥签名,密钥存放在 Actions Secrets 中:

| Secret | 内容 |
|---|---|
| `SIGNING_KEYSTORE_B64` | PKCS12 keystore 的 base64 |
| `SIGNING_KEY_ALIAS` | 密钥别名 |
| `SIGNING_KEYSTORE_PASSWORD` | keystore 和密钥的密码 |

用 `keytool -genkeypair -storetype PKCS12 -keyalg RSA -keysize 4096 -validity 10000 …` 生成,
并做好备份:一旦丢失,下一个 APK 就无法覆盖安装上一个。keystore 从不提交
(`signing/` 在 `.gitignore` 中)。

## 详细说明

<details>
<summary><b>espeak-oov 补丁改了什么</b></summary>

[`patches/espeak-oov/apply.py`](patches/espeak-oov/apply.py) 修改构建用的 sherpa-onnx 2.x
副本。每一处修改都以上游原文为锚点;如果上游新版本移动了代码,构建会直接失败,而不会编出
一个不能读英文的 APK。

- **`apply.py native SHERPA_ONNX_DIR`**
  - 加入 `cmake/espeak-ng.cmake`,并把 espeak-ng 链接进 `sherpa-onnx-core`;
  - 加入 `espeak-oov.{h,cc}`:直接调用 espeak-ng(`espeak_TextToPhonemesWithTerminator`,
    `en-us` 语音,IPA 输出),去掉 `(lang)` 标记,让 `ç` 保持为一个字符(模型里有这个音素),
    并套用 sherpa-onnx 2.0 之前为这个模型使用的替换表;
  - 加入 `zh-en-symbols.{h,cc}`(下面的符号规则);
  - `offline-tts-matcha-impl.h`:在规则 FST 之前套用符号规则;遇到词典里没有的英文词,
    先查 IPA(`||`)词典,再交给 espeak-ng,最后才跳过;超过 400 个音素 ID 的句子在词边界拆开
    (声学模型在加空白后约 1000 个 ID 以上会出错,导致引擎进程崩溃);没有可读内容的文字
    返回 0.1 秒静音,而不是报错;
  - `build-android-*.sh`:关闭 espeak-ng 的可执行程序和测试;
  - `cmake/kissfft.cmake`、`cmake/simple-sentencepiece.cmake`:按 git 提交下载上表里更新的版本;
    `cmake/kaldi-native-fbank.cmake`:下载 v1.24.0。
- **`apply.py kotlin TtsEngine.kt`**
  - 第一次启动时(以及每次更新后)把 `<modelDir>/espeak-ng-data` 从 APK 里拷到应用的私有存储,
    并把这个路径作为 `dataDir` 传入;
  - 去掉 App 里的 piper-phonemize 库。它只在 `usePhonemize` 打开时使用,而这个模型
    从不打开(在 2.0.2 的 APK 里,它多带了一份 espeak-ng-data 和四个 `.so` 文件);
  - 按 GPLv3 第 5(d) 条的要求,在 App 主界面显示 GPL 声明(版权、无担保、许可证、
    源码和许可证文本的链接),下面再显示一行构建标识,例如
    `Model: matcha-icefall-zh-en · int8 · sherpa-onnx v2.0.4 · ONNX Runtime 1.32.0`(打开 `shrink_code`
    时后面加 `· R8`)。
  - 打开 `shrink_code` 时:为 release 构建打开 R8,并为 `com.k2fsa.sherpa.onnx.**` 和 Kotlin 函数接口加上保留规则。

</details>

<details>
<summary><b>符号规则</b></summary>

在中文数字/日期规则之前,按以下顺序执行:

| 输入 | 变成 | 读作 |
|---|---|---|
| emoji、象形符号、国旗、装饰符号(★ ✓) | 删除 | — |
| 隐形字符:零宽字符(U+200B–200F、U+2060–206F、U+FEFF)、软连字符、U+034F、方向标记、韩文填充字符 | 删除 | — |
| 不换行空格等特殊空格(U+00A0、U+2000–200A、U+3000) | 普通空格 | — |
| 行首的 Markdown:`#` 标题、`>` 引用、`-` `*` `+` 列表符号 | 删除 | 只读文字 |
| 整行 Markdown:```` ``` ```` 代码块边界、`---` 分隔线、`\|---\|---\|` 表格分隔行 | 删除 | (没有其他内容时 0.1 秒静音) |
| `**粗**`、`__粗__`、`*斜*`、`~~删~~`、`` `码` `` | `粗`、`斜`、`删`、`码` | 只读文字 |
| `[文字](url)`、`![说明](url)` | `文字`、`说明` | 只读文字,不读网址 |
| `\| a \| b \|` 表格行 | `a, b` | 单元格之间停顿 |
| `a@b.com` | `A at B dot com` | 英文 |
| `https://x.io/a_b`、`www.…` | `X dot I O slash A underscore B` | 英文 |
| `¥100`、`￥100` | `100元` | 一百元 |
| `¥1,299`(千位逗号) | `1299元` | 一个完整的数 |
| `¥100万`、`¥3.5亿` | `100万元`、`3.5亿元` | 元放在万、亿后面 |
| 其他 `¥` / `￥` | `元` | 元 |
| `50%`、`50％`、`1,234%` | `百分之50`、`百分之1234` | 百分之五十 |
| `℃`、`°C`(`25°C`) | `度`(`25度`) | 二十五度 |
| `℉`、`°F`(`77℉`、`77°F`) | `华氏度`(`77华氏度`) | 七十七华氏度 |
| 其他 `°`(`90°`) | `度`(`90度`) | 九十度 |
| 连续空格;标点旁的空格 | 一个空格;删除 | (不增加停顿) |

在邮箱和网址里,一到两个字母的部分(`io`、`cn`、`uk`)逐个字母读;三个字母的 `edu` 是特例,
也逐个字母读(英语习惯读 E-D-U);其他三个字母以上的部分(`com`、`net`、`org` 和人名)当作单词读。没有协议头的裸域名(例如 `x.io`)不当作网址处理。`C#`、`C++`、`#tag`、`snake_case`、`2**3**2`、`foo__bar__baz` 和网址里的 `__` 不是 Markdown,保持不变。邮箱和百分数规则会跳过超过 256 个字符的连续内容,让很长的文字也处理得快。行内 Markdown 规则(粗体、斜体、删除线、代码、链接、图片)只处理 4096 字节以内的行:在某些特意构造的行上,它们的耗时随长度的平方增长(一行 40,000 字节要 14 秒);更长的行保留行内标记。其他符号交给
espeak-ng(`#` 读 hash,`©` 读 copyright)。单个字母读字母名,包括英文冠词 "a"。

</details>

<details>
<summary><b>为什么用 espeak-ng 而不用英文词典</b></summary>

在 macOS 上用打过补丁的 v2.0.4 命令行程序实测(2026-12-10):

- **读音相同**:对上游 `lexicon-en-us.txt` 里的 2,600 个词,词典和 espeak-ng 给出的音素完全一致。
- **更省内存**:合并词典会把峰值内存从约 270 MB 提高到 349 MB,每次加载多 0.3–0.4 秒;
  espeak-ng 只多 1–3 MB。
- **不会跳词**:词典读不出它没有收录的词。
- **最新版 espeak-ng**:和 sherpa-onnx 1.x 用的 2023 年分支相比,2,000 个随机词里有 66 个变化,
  全部是 `oɹ` → `ɔɹ`(record、performance);模型的音素集里有 `ɔ`,没有单独的 `o`。

开启 `english_lexicon` 时,[`scripts/add-english-lexicon.py`](scripts/add-english-lexicon.py)
会用同一张替换表转换 `lexicon-en-us.txt`,并合并进模型的 `lexicon.txt`。

</details>

<details>
<summary><b>每次构建检查什么</b></summary>

- **APK**:`libonnxruntime.so` 是指定的 ONNX Runtime 版本;JNI 库里有 espeak;espeak-ng 数据是只含英文的那一套(有 `en_dict`,没有
  `cmn_dict`);没有 `libpiper-phonemize-jni.so`。开启 `english_lexicon` 时,词典里有英文条目。
- **语音**:用同一份打过补丁的源码和同一个 ONNX Runtime 版本编出 Linux 版本(和 APK 一样用动态库),读一句纯英文句、
  一句词典外单词句(ChatGPT、Kubernetes)、一句符号句(`¥`、`%`、`℃`、`°C`、`℉`、`°F`、`°`、
  邮箱、网址、emoji)、一行带 186 组隐形填充字符的邮件、
  一个 1020 个字母的单词、几行 Markdown、一行 40,000 字节的未闭合链接(必须在 15 秒内完成)、
  带千位逗号和万/亿的价格、单词前的 3,900 个空白、一次使用损坏的 espeak-ng 数据的运行,以及
  [`tests/zh-en-sentences.txt`](tests/zh-en-sentences.txt)(20 句)和
  [`tests/zh-en-passages.txt`](tests/zh-en-passages.txt)(6 段)。只要引擎出错或崩溃、
  有英文词被跳过、符号读错,或者文字里还留着隐形字符或 Markdown 标记,构建就失败。int8 版用 int8 模型跑这些检查。
- **下载**:模型、声码器和 ONNX Runtime 必须与 [`scripts/checksums.txt`](scripts/checksums.txt) 里的
  SHA-256 一致;默认值以外的模型和版本只给出警告。
- **每次推送**([`checks.yaml`](.github/workflows/checks.yaml)):用两种 C++ 标准库测试符号规则
  ([`tests/symbols_test.cc`](tests/symbols_test.cc)),在默认的 sherpa-onnx 标签上打补丁,并检查脚本语法。
- 没有开启 `espeak_oov` 的构建,用 PyPI 上相同版本的 sherpa-onnx 检查
  ([`scripts/check-english.py`](scripts/check-english.py))。

Release 说明由 [`scripts/release-notes.sh`](scripts/release-notes.sh) 生成,列出每个 APK 的模型精度、
大小和 SHA-256,以及输入参数、本仓库的提交、运行页面链接、许可证和对应源码的链接;并附上
`LICENSE`、`THIRD_PARTY_NOTICES.md` 和 `LICENSES/` 里的全部文件。用相同参数再跑一次,会替换该 Release
的文件和说明;只编 fp32 或只编 int8 的运行,不会动另一种的文件。

</details>

## 反馈问题、参与贡献

有内容读错了?请[提交 issue](https://github.com/sherman-yang/matcha-icefall-tts/issues/new/choose),写上原文和你听到的读法,中文英文都可以。
[CONTRIBUTING.md](CONTRIBUTING.md) 一步步说明怎么做第一个改动,[SECURITY.md](SECURITY.md) 说明怎么报告
安全问题。如果它把你的文本读得不错,点个 star 能帮有同样需要的人找到它。

## 许可证

[GPL-3.0 或更高版本](LICENSE)。改编自 sherpa-onnx 的代码保留其
[Apache-2.0](LICENSES/Apache-2.0.txt) 声明,每个源文件都有一行 SPDX 标注。APK 里含有
espeak-ng(GPL-3.0 或更高版本),因此按 GPL 分发;它们的源码是每个 Release 说明中写明的
本仓库提交,以及其中写明的 sherpa-onnx 标签和 espeak-ng 提交。
[THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md) 列出了 APK 里每个组件的版本、版权和许可证,
[`LICENSES/`](LICENSES) 里是各许可证的全文;两者都会附在每个 Release 上,App 主界面也会
显示 GPL 声明。模型和声码器由作者在 ModelScope 上以 Apache-2.0 发布。该模型微调自
[另一个模型](https://modelscope.cn/models/dengcunqin/matcha_tts_zh_en),其模型卡提到
icefall 的“baker tts”例子,而那个例子的数据集仅限非商业用途;模型卡没有说明是否用了其中的
录音。商用前请先询问模型作者(详见
[THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md#training-data-of-the-model))。
