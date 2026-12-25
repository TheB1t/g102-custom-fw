// Copyright (c) 2026 TheB1t
// SPDX-License-Identifier: MIT

#include <libopencm3/stm32/flash.h>
#include "platform/flash.hpp"

namespace platform::flash {

    bool Region::erase_page(uint32_t addr) const {
        if (!contains(addr, kPageSize))
            return false;
        if (addr & (kPageSize - 1u))
            return false;

        flash_unlock();
        flash_erase_page(addr);
        bool ok = (FLASH_SR & FLASH_SR_PGERR) == 0;
        flash_lock();
        return ok;
    }

    bool Region::program(uint32_t addr, const uint8_t* data, uint32_t len) const {
        if (!contains(addr, len))
            return false;
        if (addr & 1u)
            return false;

        flash_unlock();
        for (uint32_t i = 0; i < len; i += 2) {
            uint16_t hw = data[i] | ((i + 1 < len ? data[i + 1] : 0xFF) << 8);
            flash_program_half_word(addr + i, hw);
            if (FLASH_SR & (FLASH_SR_PGERR | FLASH_SR_WRPRTERR)) {
                flash_lock();
                return false;
            }
        }
        flash_lock();
        return true;
    }
} // namespace platform::flash
