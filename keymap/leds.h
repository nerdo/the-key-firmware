// Copyright 2026 Dannel Albert
// SPDX-License-Identifier: GPL-2.0-or-later
//
// Shows a frame from the light engine on The Key's five WS2812 LEDs.
#pragma once

#include "glow.h"

// Each light's position on the LED data line. Placeholders until a probe
// flash shows which physical LED sits where.
#define THEKEY_LED_UNDERGLOW_A 0
#define THEKEY_LED_KEY1 1
#define THEKEY_LED_KEY2 2
#define THEKEY_LED_KEY3 3
#define THEKEY_LED_UNDERGLOW_B 4

void leds_init(void);
void leds_show(glow_frame_t frame);
