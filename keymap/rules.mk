# The firmware drives the five LEDs itself through the WS2812 driver, so
# QMK's own lighting effects are off.
RGBLIGHT_ENABLE = no
WS2812_DRIVER_REQUIRED = yes

# The CLI holds keys through a raw HID report.
RAW_ENABLE = yes

SRC += src/thekey.c src/glow.c src/leds.c src/host_hold.c
