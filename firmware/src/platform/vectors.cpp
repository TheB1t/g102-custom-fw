// Copyright (c) 2026 TheB1t
// SPDX-License-Identifier: MIT

#include <cstring>
#include <libopencm3/stm32/rcc.h>
#include <libopencm3/stm32/syscfg.h>

#include "platform/vectors.hpp"

namespace platform {

    // The linker script puts this at the start of SRAM.
    alignas(256) __attribute__((section(".vectors_sram"), used))
    static uint32_t g_vectors_sram[48];

    // Cortex-M0 has no VTOR and always takes vectors from address 0. Copy the table to
    // SRAM and map SRAM there.
    void remap_vectors(uint32_t flash_base) {
        std::memcpy(g_vectors_sram,
                    reinterpret_cast<const void*>(flash_base),
                    sizeof(g_vectors_sram));
        rcc_periph_clock_enable(RCC_SYSCFG_COMP);
        SYSCFG_CFGR1 = (SYSCFG_CFGR1 & ~SYSCFG_CFGR1_MEM_MODE) |
                       SYSCFG_CFGR1_MEM_MODE_SRAM;
    }
} // namespace platform
