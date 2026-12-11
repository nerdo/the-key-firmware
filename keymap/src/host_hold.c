// Copyright 2026 Dannel Albert
// SPDX-License-Identifier: MIT
#include "host_hold.h"

// A hold acts like pressing the keys it names: it adds them to the held keys
// and sets their lock, and leaves every other key as it was.
host_hold_edges_t host_hold_set(host_hold_t *hold, uint8_t hold_mask, uint8_t lock_mask) {
    uint8_t was  = hold->merged;
    hold->host  |= hold_mask;
    hold->lock   = (uint8_t)((hold->lock & ~hold_mask) | (lock_mask & hold_mask));
    hold->merged = hold->physical | hold->host;
    return (host_hold_edges_t){hold->merged & ~was, was & ~hold->merged};
}

// Clears only the keys the CLI names, so a release leaves the others held.
host_hold_edges_t host_hold_clear(host_hold_t *hold, uint8_t clear_mask) {
    uint8_t was  = hold->merged;
    hold->host &= (uint8_t)~clear_mask;
    hold->lock &= (uint8_t)~clear_mask;
    hold->merged = hold->physical | hold->host;
    return (host_hold_edges_t){hold->merged & ~was, was & ~hold->merged};
}

void host_hold_init(host_hold_t *hold) {
    hold->physical = 0;
    hold->host     = 0;
    hold->lock     = 0;
    hold->merged   = 0;
}

// A key the CLI holds without a lock yields to the physical key: touching the
// key takes it back, so the light follows the key instead of the CLI.
host_hold_edges_t host_hold_press(host_hold_t *hold, uint8_t key) {
    uint8_t bit = (uint8_t)(1u << key);
    uint8_t was = hold->merged;
    hold->physical |= bit;
    if ((hold->host & bit) && !(hold->lock & bit)) hold->host &= (uint8_t)~bit;
    hold->merged = hold->physical | hold->host;
    return (host_hold_edges_t){hold->merged & ~was, was & ~hold->merged};
}

host_hold_edges_t host_hold_release(host_hold_t *hold, uint8_t key) {
    uint8_t bit = (uint8_t)(1u << key);
    uint8_t was = hold->merged;
    hold->physical &= (uint8_t)~bit;
    hold->merged = hold->physical | hold->host;
    return (host_hold_edges_t){hold->merged & ~was, was & ~hold->merged};
}
