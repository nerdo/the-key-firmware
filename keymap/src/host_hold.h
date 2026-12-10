// Copyright 2026 Dannel Albert
// SPDX-License-Identifier: MIT
//
// Merges the keys the CLI holds with the keys the board holds. The glow engine
// takes press and release edges, so this unit reports which keys crossed over.
#pragma once

#include <stdint.h>

#define HOST_HOLD_KEY_COUNT 3
#define HOST_HOLD_ALL       ((1u << HOST_HOLD_KEY_COUNT) - 1)

typedef struct {
    uint8_t pressed;
    uint8_t released;
} host_hold_edges_t;

typedef struct {
    uint8_t physical;
    uint8_t host;
    uint8_t lock;
    uint8_t merged;
} host_hold_t;

void              host_hold_init(host_hold_t *hold);
host_hold_edges_t host_hold_set(host_hold_t *hold, uint8_t hold_mask, uint8_t lock_mask);
host_hold_edges_t host_hold_clear(host_hold_t *hold, uint8_t clear_mask);
host_hold_edges_t host_hold_press(host_hold_t *hold, uint8_t key);
host_hold_edges_t host_hold_release(host_hold_t *hold, uint8_t key);
