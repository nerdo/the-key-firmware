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

// What each key sends, left to right; key 1 is furthest from the USB cable.
#define THEKEY_KEY1 THEKEY_GLOBE
#define THEKEY_KEY2 RALT(KC_M)
#define THEKEY_KEY3 RALT(KC_COMM)
