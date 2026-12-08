// A stand-in for QMK's WS2812 LED driver. It keeps the colours the firmware
// last flushed, so a test can read what the LEDs would show.
#pragma once

#include <stdint.h>

typedef struct {
    uint8_t red;
    uint8_t green;
    uint8_t blue;
} fake_ws2812_colour_t;

// Forgets every flush, as if the LEDs had just been powered.
void fake_ws2812_reset(void);

// The colour LED `index` shows: the one set before the last flush.
fake_ws2812_colour_t fake_ws2812_shown(int index);
