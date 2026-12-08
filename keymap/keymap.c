// Copyright 2026 Dannel Albert
// SPDX-License-Identifier: GPL-2.0-or-later
#include QMK_KEYBOARD_H

#include "thekey.h"

const uint16_t PROGMEM keymaps[][MATRIX_ROWS][MATRIX_COLS] = {
    [0] = LAYOUT(THEKEY_KEY1, THEKEY_KEY2, THEKEY_KEY3),
};
