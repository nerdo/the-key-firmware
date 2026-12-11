# The Key firmware tests. scripts/test copies this folder to
# qmk_firmware/tests/thekey and the keymap to
# qmk_firmware/keyboards/drop/thekey/v2/keymaps/dannel before running.

EXTRAKEY_ENABLE = yes
RAW_ENABLE = yes

THEKEY_DIR = keyboards/drop/thekey/v2/keymaps/dannel

SRC += $(THEKEY_DIR)/src/thekey.c
SRC += $(THEKEY_DIR)/src/glow.c
SRC += $(THEKEY_DIR)/src/leds.c
SRC += $(THEKEY_DIR)/src/host_hold.c
SRC += tests/thekey/fake_ws2812.c

# Only src/: the keymap folder also holds keymap.c, which would replace the
# test harness's own keymap.c on the include path.
VPATH += $(THEKEY_DIR)/src
VPATH += drivers/led
