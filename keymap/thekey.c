// Copyright 2026 Dannel Albert
// SPDX-License-Identifier: GPL-2.0-or-later
#include "thekey.h"

#include "glow.h"
#include "leds.h"

static glow_t glow;

void keyboard_post_init_user(void) {
    glow_init(&glow);
    leds_init();
    leds_show(glow_frame(&glow, timer_read32()));
}

bool process_record_user(uint16_t keycode, keyrecord_t *record) {
    uint8_t key = record->event.key.col;
    if (record->event.pressed) {
        glow_press(&glow, key, timer_read32());
    } else {
        glow_release(&glow, key, timer_read32());
    }
    if (keycode == THEKEY_GLOBE) {
        // Globe has no QMK keycode, so send its consumer usage directly.
        host_consumer_send(record->event.pressed ? AC_NEXT_KEYBOARD_LAYOUT_SELECT : 0);
        return false;
    }
    return true;
}

void housekeeping_task_user(void) {
    leds_show(glow_frame(&glow, timer_read32()));
}
