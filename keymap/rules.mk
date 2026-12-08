# The firmware drives the five LEDs itself through the WS2812 driver, so
# QMK's own lighting effects are off.
RGBLIGHT_ENABLE = no
WS2812_DRIVER_REQUIRED = yes

SRC += thekey.c glow.c leds.c
