// Copyright (c) 2026 TheB1t
// SPDX-License-Identifier: MIT

#pragma once

#include <cstdint>

namespace platform {

    // Switches to the vector table at flash_base. Needed when the firmware does not start
    // at the beginning of flash.
    void remap_vectors(uint32_t flash_base);
} // namespace platform
