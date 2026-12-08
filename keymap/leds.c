// Copyright 2026 Dannel Albert
// SPDX-License-Identifier: GPL-2.0-or-later
#include "leds.h"

#include "ws2812.h"

static void set(int index, glow_colour_t colour) {
    ws2812_set_color(index, colour.red, colour.green, colour.blue);
}

void leds_init(void) {
    ws2812_init();
}

void leds_show(glow_frame_t frame) {
    set(THEKEY_LED_KEY1, frame.key[0]);
    set(THEKEY_LED_KEY2, frame.key[1]);
    set(THEKEY_LED_KEY3, frame.key[2]);
    set(THEKEY_LED_UNDERGLOW_A, frame.underglow);
    set(THEKEY_LED_UNDERGLOW_B, frame.underglow);
    ws2812_flush();
}
