// Copyright 2026 Dannel Albert
// SPDX-License-Identifier: MIT
//
// The Key's custom firmware: what each key sends, and the QMK hooks that feed
// key presses to the light engine and its frames to the LEDs.
#pragma once

#include "quantum.h"
#include "leds.h"

enum thekey_keycodes {
    THEKEY_GLOBE = SAFE_RANGE,
};

// The CLI's raw HID report: byte 0 is the opcode, byte 1 the held keys (bit 0
// is key 1), byte 2 the locked keys.
#define THEKEY_HOST_SET   1
#define THEKEY_HOST_CLEAR 2

// The last raw HID report the firmware received, so the host can check that a
// report arrived.
const uint8_t *thekey_last_report(uint8_t *length);

// What each key sends, left to right; key 1 is furthest from the USB cable.
#define THEKEY_KEY1 THEKEY_GLOBE
#define THEKEY_KEY2 RALT(KC_M)
#define THEKEY_KEY3 RALT(KC_COMM)
