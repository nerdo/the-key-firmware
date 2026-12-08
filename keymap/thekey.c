// Copyright 2026 Dannel Albert
// SPDX-License-Identifier: GPL-2.0-or-later
#include "thekey.h"

#include <stdio.h>

#include "glow.h"
#include "leds.h"

static glow_t glow;

void keyboard_post_init_user(void) {
    fprintf(stderr, "STUB:thekey.init\n");
    glow_init(&glow);
    leds_init();
}

bool process_record_user(uint16_t keycode, keyrecord_t *record) {
    fprintf(stderr, "STUB:thekey.record(col=%u,pressed=%u)\n", record->event.key.col, record->event.pressed);
    if (record->event.pressed) {
        glow_press(&glow, record->event.key.col, timer_read32());
    } else {
        glow_release(&glow, record->event.key.col, timer_read32());
    }
    return true;
}

void housekeeping_task_user(void) {
    static int logged = 0;
    if (!logged++) fprintf(stderr, "STUB:thekey.tick\n");
    leds_show(glow_frame(&glow, timer_read32()));
}
