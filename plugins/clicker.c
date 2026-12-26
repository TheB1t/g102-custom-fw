// Copyright (c) 2026 TheB1t
// SPDX-License-Identifier: MIT

// Clicks left 10 times a second while the forward button is held.

#include "mouse.h"

void tick(void) {
    uint32_t b = buttons();

    if (b & FORWARD)
        set_buttons((b & ~FORWARD) | (ms() % 100 < 50 ? LEFT : 0));
}
