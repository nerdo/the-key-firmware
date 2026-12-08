// Copyright 2026 Dannel Albert
// SPDX-License-Identifier: GPL-2.0-or-later
#include "glow.h"

// Each key's own colour at full brightness: red, green, blue.
static const glow_colour_t key_colour[GLOW_KEY_COUNT] = {
    {0xFF, 0x00, 0x00},
    {0x00, 0xFF, 0x00},
    {0x00, 0x00, 0xFF},
};

void glow_init(glow_t *glow) {
    for (int i = 0; i < GLOW_KEY_COUNT; i++) glow->key[i] = (glow_key_t){false, 0, 0};
}

// A key's brightness, 0 to 255, at `now_ms`.
static uint8_t level(const glow_key_t *key, uint32_t now_ms) {
    uint32_t elapsed = now_ms - key->start_ms;
    if (key->held) {
        uint32_t total = key->start_level + (uint32_t)255 * elapsed / GLOW_RISE_MS;
        return total > 255 ? 255 : (uint8_t)total;
    }
    uint32_t fallen = (uint32_t)255 * elapsed / GLOW_FALL_MS;
    return fallen >= key->start_level ? 0 : (uint8_t)(key->start_level - fallen);
}

static glow_colour_t scale(glow_colour_t colour, uint8_t level) {
    return (glow_colour_t){
        (uint8_t)((uint16_t)colour.red * level / 255),
        (uint8_t)((uint16_t)colour.green * level / 255),
        (uint8_t)((uint16_t)colour.blue * level / 255),
    };
}

void glow_press(glow_t *glow, uint8_t key, uint32_t now_ms) {
    if (key >= GLOW_KEY_COUNT) return;
    glow->key[key] = (glow_key_t){true, now_ms, 0};
}

void glow_release(glow_t *glow, uint8_t key, uint32_t now_ms) {
    if (key >= GLOW_KEY_COUNT) return;
    glow->key[key] = (glow_key_t){false, now_ms, level(&glow->key[key], now_ms)};
}

glow_frame_t glow_frame(const glow_t *glow, uint32_t now_ms) {
    glow_frame_t frame = {0};
    for (int i = 0; i < GLOW_KEY_COUNT; i++) {
        frame.key[i] = scale(key_colour[i], level(&glow->key[i], now_ms));
    }
    return frame;
}
