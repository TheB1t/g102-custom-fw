// Copyright (c) 2026 TheB1t
// SPDX-License-Identifier: MIT

// Board definitions for the bootloader, which is plain C.
// Pins must match board.hpp.
#pragma once

#include <stdint.h>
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

// The firmware leaves this value in the last word of SRAM to ask for DFU.
// It survives a soft reset.
#define BOOT_MAGIC              0xB007F00Du
#define BOOT_MAGIC_ADDR         (*(volatile uint32_t*)0x20003FFCu)

#define FLASH_BOOTLOADER_BASE   0x08000000u
#define FLASH_FIRMWARE_BASE     0x08004000u
#define FLASH_FIRMWARE_END      0x08020000u
