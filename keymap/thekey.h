// Copyright 2026 Dannel Albert
// SPDX-License-Identifier: GPL-2.0-or-later
//
// The Key's custom firmware: what each key sends, and the QMK hooks that feed
// key presses to the light engine and its frames to the LEDs.
#pragma once

#include "quantum.h"
#include "leds.h"

enum thekey_keycodes {
    THEKEY_GLOBE = SAFE_RANGE,
};

// Stubs: the real keystrokes are built test first.
#define THEKEY_KEY1 THEKEY_GLOBE
#define THEKEY_KEY2 KC_NO
#define THEKEY_KEY3 KC_NO
