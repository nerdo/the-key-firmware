# The Key firmware tests. scripts/test copies this folder to
# qmk_firmware/tests/thekey and the keymap to
# qmk_firmware/keyboards/drop/thekey/v2/keymaps/dannel before running.

EXTRAKEY_ENABLE = yes

THEKEY_DIR = keyboards/drop/thekey/v2/keymaps/dannel

SRC += $(THEKEY_DIR)/thekey.c
SRC += $(THEKEY_DIR)/glow.c
SRC += $(THEKEY_DIR)/leds.c
SRC += tests/thekey/fake_ws2812.c

VPATH += $(THEKEY_DIR)
VPATH += drivers/led
