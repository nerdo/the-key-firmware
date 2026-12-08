// Copyright 2026 Dannel Albert
// SPDX-License-Identifier: GPL-2.0-or-later
#include "glow.h"

void glow_init(glow_t *glow) {
    (void)glow;
}

void glow_press(glow_t *glow, uint8_t key, uint32_t now_ms) {
    (void)glow;
    (void)key;
    (void)now_ms;
}

void glow_release(glow_t *glow, uint8_t key, uint32_t now_ms) {
    (void)glow;
    (void)key;
    (void)now_ms;
}

glow_frame_t glow_frame(const glow_t *glow, uint32_t now_ms) {
    (void)glow;
    (void)now_ms;
    glow_frame_t frame = {0};
    return frame;
}
