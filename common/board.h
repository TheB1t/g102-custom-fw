// Copyright (c) 2026 TheB1t
// SPDX-License-Identifier: MIT

// Pins for the bootloader, which is plain C. They must match board.hpp.
#pragma once

#include <libopencm3/stm32/gpio.h>

// Hold at reset to stay in DFU.
#define BTN_DPI_PORT            GPIOB
#define BTN_DPI_PIN             GPIO15

// Forward side button. Leaves DFU and starts the firmware.
#define BTN_FWD_PORT            GPIOB
#define BTN_FWD_PIN             GPIO6

// Red channel of each LED. HIGH = lit.
#define LED1_PORT               GPIOB
#define LED1_PIN                GPIO9
#define LED2_PORT               GPIOA
#define LED2_PIN                GPIO6
#define LED3_PORT               GPIOA
#define LED3_PIN                GPIO7
