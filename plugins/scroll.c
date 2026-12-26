// Copyright (c) 2026 TheB1t
// SPDX-License-Identifier: MIT

// Motion scrolls while the back button is held.

#include "mouse.h"

#define COUNTS_PER_TICK 32

static int32_t rest;

void tick(void) {
    uint32_t b = buttons();

    if (!(b & BACK)) {
        rest = 0;
        return;
    }

    rest += dy();
    set_wheel(-(rest / COUNTS_PER_TICK));
    rest %= COUNTS_PER_TICK;
    set_motion(0, 0);
    set_buttons(b & ~BACK);
}
