// Copyright (c) 2026 TheB1t
// SPDX-License-Identifier: MIT

// Millisecond counter on SysTick.
// It wraps after 49 days, so compare times as (now - start) >= timeout.
#pragma once

#include <cstdint>

namespace platform {

    extern volatile uint32_t tick_ms;

    void systick_init(uint32_t ahb_hz = 48'000'000u);

    inline uint32_t now_ms() { return tick_ms; }
} // namespace platform
