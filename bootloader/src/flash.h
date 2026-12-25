// Copyright (c) 2026 TheB1t
// SPDX-License-Identifier: MIT

#pragma once

#include <stdint.h>

// True if the whole range is inside the firmware area.
int flash_is_writable(uint32_t addr, uint32_t len);

// Erases every page it touches, then writes. addr must be half-word aligned.
// Returns 0 or a negative error.
int flash_program(uint32_t addr, const uint8_t* data, uint32_t len);
