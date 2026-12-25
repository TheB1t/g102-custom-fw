// Copyright (c) 2026 TheB1t
// SPDX-License-Identifier: MIT

// Timer that is used only as an interrupt source.
#pragma once

#include <cstdint>
#include <libopencm3/cm3/nvic.h>
#include <libopencm3/stm32/rcc.h>
#include <libopencm3/stm32/timer.h>

namespace platform {

    template <uint32_t Base, rcc_periph_clken Clock, uint8_t Irq>
    struct IrqTimer {
        static void start(uint16_t prescaler, uint16_t period) {
            rcc_periph_clock_enable(Clock);
            timer_set_prescaler(Base, prescaler);
            timer_set_period(Base, period);
            timer_enable_update_event(Base);
            timer_update_on_overflow(Base);
            timer_clear_flag(Base, TIM_SR_UIF);
            timer_enable_irq(Base, TIM_DIER_UIE);
            nvic_enable_irq(Irq);
            timer_enable_counter(Base);
        }

        // Starts a new period from 0. The timer stops if period is 0.
        static void restart(uint16_t period) {
            timer_set_period(Base, period);
            TIM_CNT(Base) = 0;
        }

        // A plain write: read-modify-write could lose an update that comes in between.
        static void clear_irq() { TIM_SR(Base) = static_cast<uint32_t>(~TIM_SR_UIF); }
    };
} // namespace platform
