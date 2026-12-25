// Copyright (c) 2026 TheB1t
// SPDX-License-Identifier: MIT

// Writes to the internal flash.
#pragma once

#include <cstdint>

namespace platform::flash {

    constexpr uint32_t kPageSize = 2048u;

    // Range that can be erased and written. Everything outside is refused.
    // Both operations return false if they are refused or if the flash reports an error.
    struct Region {
        uint32_t base;
        uint32_t size;

        bool contains(uint32_t addr, uint32_t len) const {
            return addr >= base && len <= size && addr - base <= size - len;
        }

        // addr must be page aligned.
        bool erase_page(uint32_t addr) const;

        // addr must be half-word aligned.
        bool program(uint32_t addr, const uint8_t* data, uint32_t len) const;
    };
} // namespace platform::flash
