// Copyright 2026 Dannel Albert
// SPDX-License-Identifier: MIT
#include "thekey.h"

#include "host_hold.h"
#include "glow.h"
#include "leds.h"
#include "raw_hid.h"

static glow_t      glow;
static host_hold_t host_hold;

// Feeds the glow engine the keys that crossed between held and unheld.
static void apply_edges(host_hold_edges_t edges) {
    uint32_t now = timer_read32();
    for (uint8_t key = 0; key < HOST_HOLD_KEY_COUNT; key++) {
        if (edges.pressed & (1u << key)) glow_press(&glow, key, now);
        if (edges.released & (1u << key)) glow_release(&glow, key, now);
    }
}

void keyboard_post_init_user(void) {
    glow_init(&glow);
    host_hold_init(&host_hold);
    leds_init();
    leds_show(glow_frame(&glow, timer_read32()));
}

bool process_record_user(uint16_t keycode, keyrecord_t *record) {
    uint8_t key = record->event.key.col;
    apply_edges(record->event.pressed ? host_hold_press(&host_hold, key) : host_hold_release(&host_hold, key));

    if (keycode == THEKEY_GLOBE) {
        // Globe has no QMK keycode, so send its consumer usage directly.
        host_consumer_send(record->event.pressed ? AC_NEXT_KEYBOARD_LAYOUT_SELECT : 0);
        return false;
    }
    return true;
}

static uint8_t last_report[32];
static uint8_t last_length;

const uint8_t *thekey_last_report(uint8_t *length) {
    *length = last_length;
    return last_report;
}

// The CLI's report: byte 0 is the opcode, byte 1 the held keys, byte 2 the
// locked keys.
void raw_hid_receive(uint8_t *data, uint8_t length) {
    // Keep and echo the report, so the host can see what arrived.
    for (uint8_t i = 0; i < length && i < sizeof(last_report); i++) last_report[i] = data[i];
    last_length = length;
    raw_hid_send(data, length);

    if (length < 3) return;
    switch (data[0]) {
        case THEKEY_HOST_SET:
            apply_edges(host_hold_set(&host_hold, data[1], data[2]));
            break;
        case THEKEY_HOST_CLEAR:
            apply_edges(host_hold_clear(&host_hold, data[1]));
            break;
        default:
            break;
    }
}

void housekeeping_task_user(void) {
    leds_show(glow_frame(&glow, timer_read32()));
}
