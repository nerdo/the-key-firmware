// Copyright 2026 Dannel Albert
// SPDX-License-Identifier: GPL-2.0-or-later
//
// Shows a frame from the light engine on The Key's five WS2812 LEDs.
#pragma once

#include "glow.h"

// Each light's position on the LED data line, read off the board with the
// probe in tools/led-probe on 2026-12-08: position 0 is the large LED at the
// USB cable end, 1 the large LED at the far end, then keys 1, 2 and 3.
#define THEKEY_LED_UNDERGLOW_A 0
#define THEKEY_LED_UNDERGLOW_B 1
#define THEKEY_LED_KEY1 2
#define THEKEY_LED_KEY2 3
#define THEKEY_LED_KEY3 4

void leds_init(void);
void leds_show(glow_frame_t frame);
