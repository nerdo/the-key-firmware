// Copyright 2026 Dannel Albert
// SPDX-License-Identifier: GPL-2.0-or-later
//
// The light engine: which keys are held, and since when, in; the colour of
// each light at a given time out. It reads no clock and touches no hardware.
#pragma once

#include <stdbool.h>
#include <stdint.h>

#define GLOW_KEY_COUNT 3

typedef struct {
    uint8_t red;
    uint8_t green;
    uint8_t blue;
} glow_colour_t;

// One colour per key's own LED, and one shared by both underglow LEDs.
typedef struct {
    glow_colour_t key[GLOW_KEY_COUNT];
    glow_colour_t underglow;
} glow_frame_t;

// How long a light takes to rise from off to full brightness, on a smoothstep
// curve (the Aurora Corne's RISE_MS).
#define GLOW_RISE_MS 48
// How long a light takes to fade from full to off: the Aurora Corne's
// FADE_MS_AT_SPEED_1 (3000) at its default speed, 3.
#define GLOW_FALL_MS 1000

// One key's light: whether it has ever been lit, whether its key is held,
// when it was last pressed and from what level it rose, and how long after
// that press its fade starts (the release, or the peak if that came later).
typedef struct {
    bool     lit;
    bool     held;
    uint32_t press_ms;
    float    press_level;
    uint32_t fade_after_ms;
} glow_key_t;

typedef struct {
    glow_key_t key[GLOW_KEY_COUNT];
} glow_t;

void         glow_init(glow_t *glow);
void         glow_press(glow_t *glow, uint8_t key, uint32_t now_ms);
void         glow_release(glow_t *glow, uint8_t key, uint32_t now_ms);
glow_frame_t glow_frame(const glow_t *glow, uint32_t now_ms);
