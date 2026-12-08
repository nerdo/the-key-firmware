// Copyright 2026 Dannel Albert
// SPDX-License-Identifier: GPL-2.0-or-later
#include "glow.h"

#include <stdio.h>

void glow_init(glow_t *glow) {
    glow->stub_last_key = 0xFF;
}

void glow_press(glow_t *glow, uint8_t key, uint32_t now_ms) {
    fprintf(stderr, "STUB:glow.press(key=%u)\n", key);
    glow->stub_last_key = key;
}

void glow_release(glow_t *glow, uint8_t key, uint32_t now_ms) {
    fprintf(stderr, "STUB:glow.release(key=%u)\n", key);
}

glow_frame_t glow_frame(const glow_t *glow, uint32_t now_ms) {
    static int logged = 0;
    if (!logged++) fprintf(stderr, "STUB:glow.frame\n");
    // Deliberately wrong: 5A everywhere, with the last key pressed echoed in blue.
    glow_colour_t stub = {0x5A, 0x5A, glow->stub_last_key};
    glow_frame_t  frame;
    for (int i = 0; i < GLOW_KEY_COUNT; i++) frame.key[i] = stub;
    frame.underglow = stub;
    return frame;
}
