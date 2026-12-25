// Copyright (c) 2026 TheB1t
// SPDX-License-Identifier: MIT

// Flash access for DFU. Writes outside the firmware area are refused, so the
// bootloader cannot overwrite itself.

#include <libopencm3/stm32/flash.h>
#include "flash.h"
#include "memory_map.h"

#define PAGE_SIZE 2048u

int flash_is_writable(uint32_t addr, uint32_t len) {
    if (addr < FLASH_FIRMWARE_BASE)
        return 0;
    if (addr + len > FLASH_FIRMWARE_END)
        return 0;

    return 1;
}

int flash_program(uint32_t addr, const uint8_t* data, uint32_t len) {
    if (!flash_is_writable(addr, len))
        return -1;
    if (addr & 1u)
        return -1;

    flash_unlock();

    for (uint32_t a = addr & ~(PAGE_SIZE - 1u); a < addr + len; a += PAGE_SIZE) {
        flash_erase_page(a);
        if (FLASH_SR & FLASH_SR_PGERR) {
            flash_lock();
            return -2;
        }
    }

    for (uint32_t i = 0; i < len; i += 2) {
        uint16_t hw = data[i] | ((i + 1 < len ? data[i + 1] : 0xFF) << 8);
        flash_program_half_word(addr + i, hw);
        if (FLASH_SR & (FLASH_SR_PGERR | FLASH_SR_WRPRTERR)) {
            flash_lock();
            return -3;
        }
    }

    flash_lock();
    return 0;
}
