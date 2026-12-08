// Copyright 2026 Dannel Albert
// SPDX-License-Identifier: GPL-2.0-or-later
//
// Diagnostic firmware: lights each position on the LED data line in its own
// colour and keeps it there, so a person can say where each position sits.
//   0 red, 1 green, 2 blue, 3 white, 4 purple
#include QMK_KEYBOARD_H

#include "ws2812.h"

const uint16_t PROGMEM keymaps[][MATRIX_ROWS][MATRIX_COLS] = {
    [0] = LAYOUT(KC_NO, KC_NO, KC_NO),
};

void keyboard_post_init_user(void) {
    ws2812_init();
    ws2812_set_color(0, 0x40, 0x00, 0x00);
    ws2812_set_color(1, 0x00, 0x40, 0x00);
    ws2812_set_color(2, 0x00, 0x00, 0x40);
    ws2812_set_color(3, 0x40, 0x40, 0x40);
    ws2812_set_color(4, 0x40, 0x00, 0x40);
    ws2812_flush();
}
