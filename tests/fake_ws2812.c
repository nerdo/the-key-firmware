#include "fake_ws2812.h"

#include <stdbool.h>

#include "ws2812.h"

static fake_ws2812_colour_t pending[WS2812_LED_COUNT];
static fake_ws2812_colour_t shown[WS2812_LED_COUNT];
static bool                 flushed = false;

// What a test reads before the firmware ever flushes: no firmware colour,
// so "off" has to be sent rather than assumed.
static const fake_ws2812_colour_t never_flushed = {0xEE, 0xEE, 0xEE};

void ws2812_init(void) {}

void ws2812_set_color(int index, uint8_t red, uint8_t green, uint8_t blue) {
    if (index < 0 || index >= WS2812_LED_COUNT) return;
    pending[index] = (fake_ws2812_colour_t){red, green, blue};
}

void ws2812_set_color_all(uint8_t red, uint8_t green, uint8_t blue) {
    for (int i = 0; i < WS2812_LED_COUNT; i++) ws2812_set_color(i, red, green, blue);
}

void ws2812_flush(void) {
    for (int i = 0; i < WS2812_LED_COUNT; i++) shown[i] = pending[i];
    flushed = true;
}

fake_ws2812_colour_t fake_ws2812_shown(int index) {
    return flushed ? shown[index] : never_flushed;
}

void fake_ws2812_reset(void) {
    flushed = false;
}
