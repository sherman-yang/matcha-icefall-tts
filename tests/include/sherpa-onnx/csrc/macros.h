// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (c) 2026 sherman-yang (matcha-icefall-tts)
//
// Stand-in for sherpa-onnx's macros.h, for tests/symbols_test.cc only.
#pragma once

#include <cstdio>

#define SHERPA_ONNX_LOGE(...)     \
  do {                            \
    fprintf(stderr, __VA_ARGS__); \
    fprintf(stderr, "\n");        \
  } while (0)
