# Changelog

What changed for people who use the APK. The first three numbers of a version
are the sherpa-onnx version, the fourth is the build of this project.

## 2.0.4.9

Released on 2027-01-01.

- Reads `10%-20%` as a range: 百分之十到百分之二十. Contributed by
  [@th749bvkdm-sys](https://github.com/th749bvkdm-sys).
- Reads a price or percentage only from its own line: 万 at the start of the
  next line no longer becomes part of the price.

## 2.0.4.8

Released on 2027-01-01.

- Reads Markdown texts such as AI answers better: pauses after headings, list
  items and table rows, says "Code omitted" instead of reading program code,
  and leaves out task boxes, footnote marks and HTML tags.
- Shows its own version in the app and in the file name.

## 2.0.4

Released on 2026-12-10, last rebuilt on 2027-01-01.

Rebuilt on 2027-01-01:

- Reads prices and percentages with thousands commas as one number, and puts 元
  after 万 and 亿: `¥1,299` is 1299元, `¥3.5亿` is 3.5亿元.
- No longer at risk of crashing on a line that starts with hundreds of blanks.
- Keeps reading Chinese if its English data is damaged, and keeps that data in
  the app's private storage.
- Keeps `**` in `2**3**2` and `__` in `foo__bar__baz` and web addresses, instead
  of dropping characters.
- Handles one unbroken run of tens of thousands of characters quickly.
- Adds license texts that were missing.

Everything else in this version:

- Reads any English word with espeak-ng.
- Reads ¥, %, ℃, ℉, e-mail addresses and web addresses as words; skips emoji,
  invisible characters and Markdown markup.
- Splits very long sentences instead of failing.
- Comes as an int8 APK (53 MB, needs less memory) and an fp32 APK (131 MB, sounds
  better).
- Uses ONNX Runtime 1.32.0.
