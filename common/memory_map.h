// Copyright (c) 2026 TheB1t
// SPDX-License-Identifier: MIT

// Memory layout shared by the bootloader (C) and the firmware (C++).
// Keep in sync with the linker scripts.
#pragma once

#include <stdint.h>

#define FLASH_FIRMWARE_BASE     0x08004000u
#define FLASH_FIRMWARE_END      0x08020000u

// The firmware leaves this value in the last word of SRAM to ask for DFU.
// It survives a soft reset.
#define BOOT_MAGIC              0xB007F00Du
#define BOOT_MAGIC_ADDR         (*(volatile uint32_t*)0x20003FFCu)
