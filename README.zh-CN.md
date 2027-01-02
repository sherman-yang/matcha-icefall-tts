# matcha-icefall-tts

[![最新版本](https://img.shields.io/github/v/release/sherman-yang/matcha-icefall-tts?label=APK)](https://github.com/sherman-yang/matcha-icefall-tts/releases/latest)
[![许可证: GPL v3+](https://img.shields.io/badge/license-GPL--3.0--or--later-blue)](LICENSE)

[English](README.md) | **中文**

matcha-icefall-tts 是一个安卓离线语音合成(TTS)引擎,用同一个声音朗读中文、英文和**中英文混合**的文本。
安装 APK,在系统设置里选中它,使用系统语音输出的应用就能用它朗读。这个应用没有联网权限。

- 📄 **朗读 Markdown:** ChatGPT、Claude 的回答和 `.md` 文档,不会把符号读出来。
- 🗣️ **中文、英文、中英文混合都能读:** 始终是同一个声音,不漏词。
- 🪶 **运行内存小:** int8 模型的峰值内存比原始模型少 35%,也不加载庞大的英文词典。

它基于 [sherpa-onnx](https://github.com/k2-fsa/sherpa-onnx) 和 `matcha-icefall-zh-en` 模型构建。
从 sherpa-onnx v2.0.0 起,该模型的官方 APK 会跳过所有英文单词,因为 espeak-ng 被移除了
([上游 PR #4055](https://github.com/k2-fsa/sherpa-onnx/pull/4055))。这个版本把 espeak-ng 加了回来,
所以英文单词会被读出来。

![一段中英文混合的 Markdown 文本,以及三个特点:朗读 Markdown、中英文混合、运行内存小](docs/social-preview.png)

**下载:** [最新 APK](https://github.com/sherman-yang/matcha-icefall-tts/releases/latest)(arm64-v8a,Android 5.0 或更高版本;int8 版为
53 MB,fp32 版为 131 MB)

## Listen / 试听

Turn the sound on: six mixed sentences, one in English, then a Markdown text.
This is the fp32 voice, recorded from the automatic build and not from a phone.

打开声音试听：六个中英文混合句、一句英文，然后是一段 Markdown 文本。这是 fp32
版的声音，来自自动构建，不是手机录音。

https://github.com/user-attachments/assets/228e815d-a7dc-4f9a-b5e9-3d354d7fab26

## 什么时候适合用

- 你想听文章、电子书、聊天或手机通知,中文、英文或中英混合都可以。
- 你经常听 Markdown 格式的 AI 回答(ChatGPT、Claude 等),或者 Markdown 文档和笔记。
- 你想在没有网络、没有云端账号的情况下朗读。
- 你用过这个模型的 sherpa-onnx APK,升级到 2.0 之后英文不出声了。

如果你需要多个声音、中英文以外的语言、iOS,或者手机是 32 位处理器,请选别的方案。

## 朗读 AI 回答和 Markdown 文档

matcha-icefall-tts 只读 Markdown 文档里的文字,不读标记:

| Markdown | 听到的内容 |
|---|---|
| `## 今天的部署计划` | 今天的部署计划,然后停顿 |
| ``1. **安装依赖**：运行 `npm install`。`` | 1. 安装依赖：运行 npm install。 |
| `打开[官方文档](https://example.com/docs)` | 打开官方文档 |
| `\| Redis \| 正常 \|` | Redis，正常 |
| `- [x] 备份 database` | 备份 database |
| 以 ```` ```bash ```` 开头的代码块 | “Code omitted” |

每次构建都会朗读[一整段 Markdown 文本](tests/markdown-answer.md),结果只要差一个字符,构建就失败。
公式还不能正确朗读;没有标明语言的代码块会被读出来;听不出任务是否已勾选。发送 Markdown 原文还是纯文本,
由你使用的阅读应用决定,两种都能读。

## 功能

- 📄 **朗读 Markdown**:AI 回答、`.md` 文档和笔记。标题、列表、表格、链接、粗体和斜体只读文字,不读符号;
  程序代码不会念出来,而是读作“Code omitted”。
- 🗣️ **任何英文单词都能读**,包括人名和新词(ChatGPT、Kubernetes),使用最新版 espeak-ng。
- 🀄 **中文数字、日期和电话号码**由模型自带的规则 FST 处理(`100` → 一百)。
- 🔣 **符号读得合理**:`¥100` → 一百元,`¥3.5亿` → 3.5亿元,`50%` → 百分之五十,`25℃` 和 `25°C` → 二十五度,
  `77℉` 和 `77°F` → 七十七华氏度,`a@b.com` → "A at B dot com";emoji 和隐形字符(邮件预览的填充字符)
  跳过不读。
- 🛡️ **不会被怪文字弄崩溃**:超过 400 个音素 ID 的句子(包括超长单词)在词边界拆开,
  没有可读内容的文字返回 0.1 秒静音而不是报错;行内 Markdown 规则只处理 4 KB 以内的行,
  特意构造的超长行不会卡住引擎。符号规则或英文数据出错时,其余内容照样会读。
- ⚡ **流式播放**:读完第一句就开始出声,不用等整段合成完。
- 🪶 **精简**:espeak-ng 数据只保留英文(0.9 MB,全部语言是 30.2 MB),去掉了用不到的库,
  App 代码用 R8 压缩(17.4 → 2.7 MB),峰值内存比带英文词典的版本少约 79 MB(在 macOS 上实测)。
  int8 版的模型比 fp32 小 60%、快 36%,峰值内存少 35%(macOS,6 段测试段落);fp32 音质更好。
- ✅ **每次构建都有测试**:20 句中英混合句、6 段长段落、一句符号句、一封带隐形填充字符的邮件、
  一个超长单词、几行 Markdown、一整段 Markdown 文本和一行 40,000 字节的未闭合链接(15 秒内)全部通过,才会发布 Release。

## 安装

1. 从[最新版本](https://github.com/sherman-yang/matcha-icefall-tts/releases/latest)下载 APK
   (arm64-v8a,Android 5.0 或更高)。里面有两个:文件名以 `-int8` 结尾的更省内存,
   也更小、更快;以 `-fp32` 结尾的音质更好。按自己的需求选择,两个只能装一个。
2. 如果装了官方的 sherpa-onnx TTS 引擎,先卸载它:签名密钥不同。本仓库以后发布的版本
   可以互相直接覆盖安装。
3. **设置 → 文字转语音输出** → 选择 sherpa-onnx 引擎。

第一次启动时,引擎会把 espeak-ng 数据(7 个文件)拷到应用的私有存储;只有更新之后才会再拷一次。

## 常见问题

### 为什么 sherpa-onnx 的 TTS 引擎会跳过英文单词?

sherpa-onnx v2.0.0 移除了 espeak-ng,而 `matcha-icefall-zh-en` 模型自带的词表里没有英文。于是每个
英文单词都会被记为 `OOV word skipped`,不发声。matcha-icefall-tts 专门为这些词把 espeak-ng
加了回来。

### 能读 ChatGPT 或 Claude 的回答吗?

能。这些回答用的格式就是 Markdown,matcha-icefall-tts 可以朗读:标题、列表、表格、链接和粗体只读文字,
不读符号;程序代码不会念出来,而是读作“Code omitted”。

### 可以离线使用吗?

matcha-icefall-tts 完全不需要网络:模型、声码器和英文数据都在 APK 里。应用没有联网权限,无法把你的文本
发送到任何地方。

### 应该装 int8 还是 fp32 的 APK?

按自己的需求选择:

- **int8 省内存。** 峰值内存少 35%,速度更快,大小是 53 MB,而 fp32 是 131 MB。手机内存小就选它。
  文件名以 `-int8.apk` 结尾。
- **fp32 音质更好。** 使用原始精度的模型文件。手机内存充足就选它。

两者只能装一个。想换的话,直接安装另一个覆盖即可。

### 为什么有的应用提示不支持英文?

引擎向安卓声明的语言是中文,所以应用向系统请求英文语音时,得到的回答是不支持。请在那个应用里选择
中文:英文照样会读,从单个单词到整篇文章都可以。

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

## 工作原理

```
文字 ─► 符号规则 ─► 中文数字/日期规则 ─┬► 中文词典(拼音)
                                      └► espeak-ng(英文,en-us)
     ─► matcha 声学模型 ─► vocos 声码器 ─► 音频
```

workflow 按发布标签检出上游 sherpa-onnx,把 [`patches/espeak-oov`](patches/espeak-oov)
打到构建用的副本上,只编译一个模型、一种 CPU 架构的 APK,签名、测试,然后发布成 GitHub Release。
本仓库不保存也不修改上游源码。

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
