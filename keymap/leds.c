// Copyright 2026 Dannel Albert
// SPDX-License-Identifier: GPL-2.0-or-later
#include "leds.h"

#include <stdio.h>

#include "ws2812.h"

void leds_init(void) {
    fprintf(stderr, "STUB:leds.init\n");
}

void leds_show(glow_frame_t frame) {
    static int logged = 0;
    if (!logged++) fprintf(stderr, "STUB:leds.show\n");
    // Passes the frame through untouched, all five LEDs from key 1's colour.
    for (int i = 0; i < 5; i++) ws2812_set_color(i, frame.key[0].red, frame.key[0].green, frame.key[0].blue);
    ws2812_flush();
}
