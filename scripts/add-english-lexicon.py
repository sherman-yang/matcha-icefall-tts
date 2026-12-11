#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later AND Apache-2.0
# Copyright (c) 2026 sherman-yang (matcha-icefall-tts)
# REPLACEMENTS is the kReplacements table of sherpa-onnx
# sherpa-onnx/csrc/matcha-tts-lexicon.cc (Copyright (c) 2025 Xiaomi
# Corporation, Apache License 2.0, see LICENSES/Apache-2.0.txt).
"""Append English entries to the matcha-icefall-zh-en lexicon for sherpa-onnx >= 2.0.

sherpa-onnx 2.0 removed espeak-ng, so the zh-en model can only speak English
words that are in its lexicon, and the model's own lexicon.txt has none.
Upstream publishes an English lexicon (tts-models/lexicon-en-us.txt) in raw
espeak IPA. Before 2.0, sherpa-onnx rewrote espeak IPA for this model with a
fixed replacement table (kReplacements in sherpa-onnx/csrc/matcha-tts-lexicon.cc,
upstream PR #2853) before mapping it to tokens; 2.0 no longer does. This script
applies the same table, so the model gets the symbols it was trained on.

For each single-word entry `word || p1 p2 ...` of the English lexicon:
  1. join the phonemes into one string (what espeak returned for the word),
  2. apply the replacements in the original order,
  3. keep only codepoints present in tokens.txt (pre-2.0 skipped the others too),
  4. write `word || c1 c2 ...`, one codepoint per phoneme.

Multi-word entries are skipped: the lexicon format cannot carry the space token
between words, and pre-2.0 phonemized one word at a time anyway.

The entries are appended to the zh lexicon in place, so the model keeps a
single lexicon file (sherpa-onnx keeps the longest-phrase limit of the last
lexicon file it loads, so a separate English file could cut Chinese phrases).

Usage: add-english-lexicon.py ZH_LEXICON TOKENS EN_LEXICON
"""

import sys
import unicodedata

# Same entries and order as kReplacements before sherpa-onnx 2.0.
REPLACEMENTS = [
    ("ɝ", "ɜɹ"),
    ("ɚ", "əɹ"),
    ("eɪ", "A"),
    ("aɪ", "I"),
    ("ɔɪ", "Y"),
    ("oʊ", "O"),
    ("əʊ", "O"),
    ("aʊ", "W"),
    ("tʃ", "ʧ"),
    ("dʒ", "ʤ"),
    ("ː", ""),
    ("g", "ɡ"),
    ("r", "ɹ"),
    ("e", "ɛ"),
]

MARKER = "# English entries added by add-english-lexicon.py"


def normalize_key(key: str) -> str:
    return unicodedata.normalize("NFC", key).lower()


def read_tokens(path: str) -> set:
    tokens = set()
    with open(path, encoding="utf-8") as f:
        for line in f:
            # "<symbol> <id>"; the symbol itself may be a space ("  1").
            line = line.rstrip("\n")
            i = line.rfind(" ")
            if i >= 1:
                tokens.add(line[:i])
    return tokens


def main() -> None:
    if len(sys.argv) != 4:
        sys.exit(__doc__)
    zh_path, tokens_path, en_path = sys.argv[1:]

    tokens = read_tokens(tokens_path)

    with open(zh_path, encoding="utf-8") as f:
        zh_lines = f.read().splitlines()
    if MARKER in zh_lines:
        sys.exit(f"{zh_path} already contains English entries")
    zh_keys = set()
    for line in zh_lines:
        if line and not line.startswith("#"):
            zh_keys.add(normalize_key(line.split("||")[0].split()[0]))

    out = []
    seen = set()
    skipped_multi = skipped_dup = skipped_empty = 0
    dropped = {}
    with open(en_path, encoding="utf-8") as f:
        for line in f:
            line = line.rstrip("\n")
            if not line or line.startswith("#") or "||" not in line:
                continue
            word, phones = line.split("||", 1)
            word = word.strip()
            if len(word.split()) != 1:
                skipped_multi += 1
                continue
            key = normalize_key(word)
            if key in zh_keys or key in seen:
                skipped_dup += 1
                continue
            s = "".join(phones.split())
            for a, b in REPLACEMENTS:
                s = s.replace(a, b)
            cps = []
            for c in s:
                if c in tokens:
                    cps.append(c)
                else:
                    dropped[c] = dropped.get(c, 0) + 1
            if not cps:
                skipped_empty += 1
                continue
            seen.add(key)
            out.append(f"{word} || {' '.join(cps)}")

    with open(zh_path, "w", encoding="utf-8") as f:
        for line in zh_lines:
            f.write(line + "\n")
        f.write(MARKER + "\n")
        for line in out:
            f.write(line + "\n")

    print(f"zh entries: {len(zh_keys)}")
    print(f"English entries added: {len(out)}")
    print(
        f"skipped: multi-word {skipped_multi}, duplicate {skipped_dup}, "
        f"empty after mapping {skipped_empty}"
    )
    if dropped:
        shown = ", ".join(
            f"U+{ord(c):04X} {c!r} x{n}"
            for c, n in sorted(dropped.items(), key=lambda x: -x[1])
        )
        print(f"codepoints not in tokens.txt (dropped): {shown}")


if __name__ == "__main__":
    main()
