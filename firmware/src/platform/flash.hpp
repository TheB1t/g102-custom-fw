// Copyright (c) 2026 TheB1t
// SPDX-License-Identifier: MIT

// Flash access for persistent settings. Only the settings pages can be written.
#pragma once

#include <cstdint>
#include <cstddef>

namespace platform::flash {

    constexpr uint32_t kPageSize = 2048u;

    // Both return false on a flash error or if the range is not allowed.
    // addr must be page aligned for erase_page() and half-word aligned for program().
    bool erase_page(uint32_t addr);
    bool program(uint32_t addr, const uint8_t* data, uint32_t len);

    // The settings pages come from firmware/link.ld.
    bool is_settings_range(uint32_t addr, uint32_t len);
} // namespace platform::flash
