// Copyright (c) 2026 TheB1t
// SPDX-License-Identifier: MIT

// The LEDs go from red to blue with the speed of the mouse.

#include "mouse.h"

static uint32_t level;      // 0..255

void tick(void) {
    int32_t  x     = dx();
    int32_t  y     = dy();
    uint32_t speed = (x < 0 ? -x : x) + (y < 0 ? -y : y);

    level = (level * 31 + (speed > 32 ? 255 : speed * 8)) / 32;
    for (uint32_t i = 0; i < 3; i++)
        set_led(i, (255 - level) << 16 | level);
}
