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
    for (int i = 0; i < GLOW_KEY_COUNT; i++) glow->key[i] = (glow_key_t){false, false, 0, 0.0f, 0};
}

// Eases from 0 to 1 as `x` goes from 0 to 1, slow at both ends.
static float smoothstep(float x) {
    return x * x * (3.0f - 2.0f * x);
}

// A key's level, 0 to 1, at `now_ms`. Capping each elapsed time at its
// curve's length keeps a key held or released for hours at its end level.
static float level(const glow_key_t *key, uint32_t now_ms) {
    if (!key->lit) return 0.0f;
    uint32_t since_press = now_ms - key->press_ms;
    if (!key->held && since_press >= key->fade_after_ms) {
        uint32_t fading = since_press - key->fade_after_ms;
        if (fading > GLOW_FALL_MS) fading = GLOW_FALL_MS;
        float left = 1.0f - (float)fading / GLOW_FALL_MS;
        return left * left;
    }
    if (since_press > GLOW_RISE_MS) since_press = GLOW_RISE_MS;
    float s = key->press_level;
    return s + (1.0f - s) * smoothstep((float)since_press / GLOW_RISE_MS);
}

// A level's brightness, 0 to 255: the level squared, closer to how bright the
// eye sees it, rounded down.
static uint8_t brightness(float level) {
    return (uint8_t)(255.0f * level * level);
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
    glow->key[key] = (glow_key_t){true, true, now_ms, level(&glow->key[key], now_ms), 0};
}

void glow_release(glow_t *glow, uint8_t key, uint32_t now_ms) {
    if (key >= GLOW_KEY_COUNT) return;
    glow_key_t *light   = &glow->key[key];
    uint32_t    held_ms = now_ms - light->press_ms;
    light->held          = false;
    light->fade_after_ms = held_ms > GLOW_RISE_MS ? held_ms : GLOW_RISE_MS;
}

glow_frame_t glow_frame(const glow_t *glow, uint32_t now_ms) {
    glow_frame_t frame = {0};
    for (int i = 0; i < GLOW_KEY_COUNT; i++) {
        frame.key[i] = scale(key_colour[i], brightness(level(&glow->key[i], now_ms)));
        // Each key lights its own channel, so the sums stay within 255.
        frame.underglow.red += frame.key[i].red;
        frame.underglow.green += frame.key[i].green;
        frame.underglow.blue += frame.key[i].blue;
    }
    return frame;
}
