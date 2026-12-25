// Copyright (c) 2026 TheB1t
// SPDX-License-Identifier: MIT

#pragma once

#include <stdbool.h>
#include <stdint.h>

extern volatile uint32_t tick_ms;

// Sets up the LEDs and SysTick. The core must already run at 48 MHz.
void led_indicator_init(void);

// Software PWM. Call as often as possible.
void led_indicator_tick(void);
