// Copyright (c) 2026 TheB1t
// SPDX-License-Identifier: MIT

#include <libopencm3/cm3/nvic.h>
#include <libopencm3/stm32/rcc.h>
#include <libopencm3/stm32/timer.h>
#include <libopencm3/stm32/gpio.h>

#include "drivers/lighting.hpp"
#include "platform/gpio.hpp"
#include "board.hpp"

namespace drivers {

    using Board = board::G102;

    // 5 us per tick at 48 MHz. A refresh takes 1024 ticks, about 195 Hz.
    static constexpr uint16_t kPrescaler = 239;
    static constexpr uint8_t  kPhaseCount = 10;

    template <>
    const Lighting<Board>::PinRef Lighting<Board>::pins_[9] = {
        {Board::Led1R::port, Board::Led1R::mask},
        {Board::Led1G::port, Board::Led1G::mask},
        {Board::Led1B::port, Board::Led1B::mask},
        {Board::Led2R::port, Board::Led2R::mask},
        {Board::Led2G::port, Board::Led2G::mask},
        {Board::Led2B::port, Board::Led2B::mask},
        {Board::Led3R::port, Board::Led3R::mask},
        {Board::Led3G::port, Board::Led3G::mask},
        {Board::Led3B::port, Board::Led3B::mask},
    };

    template <> Lighting<Board>* Lighting<Board>::instance_ = nullptr;

    template <>
    void Lighting<Board>::off() {
        for (auto& d : duty_)
            d = 0;
        for (const auto& p : pins_)
            gpio_clear(p.port, p.mask);
    }

    template <>
    void Lighting<Board>::init() {
        instance_ = this;

        rcc_periph_clock_enable(RCC_GPIOA);
        rcc_periph_clock_enable(RCC_GPIOB);
        Board::Led1R::setup_output_pp();
        Board::Led1G::setup_output_pp();
        Board::Led1B::setup_output_pp();
        Board::Led2R::setup_output_pp();
        Board::Led2G::setup_output_pp();
        Board::Led2B::setup_output_pp();
        Board::Led3R::setup_output_pp();
        Board::Led3G::setup_output_pp();
        Board::Led3B::setup_output_pp();
        off();

        rcc_periph_clock_enable(RCC_TIM6);
        timer_set_prescaler(TIM6, kPrescaler);
        timer_set_period(TIM6, 511);   // the ISR sets the real one
        timer_enable_update_event(TIM6);
        timer_update_on_overflow(TIM6);
        timer_clear_flag(TIM6, TIM_SR_UIF);
        timer_enable_irq(TIM6, TIM_DIER_UIE);
        nvic_enable_irq(NVIC_TIM6_DAC_IRQ);
        timer_enable_counter(TIM6);
    }

    template <>
    void Lighting<Board>::set(uint8_t led, uint8_t r, uint8_t g, uint8_t b) {
        if (led < 1 || led > kLedCount)
            return;
        uint8_t base = (led - 1) * 3;
        duty_[base + 0] = r;
        duty_[base + 1] = g;
        duty_[base + 2] = b;
    }

    template <>
    void Lighting<Board>::set_base(uint8_t led, uint8_t r, uint8_t g, uint8_t b) {
        if (led < 1 || led > kLedCount)
            return;
        uint8_t i = (led - 1) * 3;
        base_[i + 0] = r;
        base_[i + 1] = g;
        base_[i + 2] = b;
    }

    template <>
    void Lighting<Board>::tick(uint32_t now_ms) {
        // 512 steps of 8 ms, about 4 s per breath.
        if ((now_ms - last_breath_ms_) < 8u)
            return;
        last_breath_ms_ = now_ms;

        uint16_t t = static_cast<uint16_t>((now_ms >> 3) & 0x1FFu);
        uint16_t bright = (t < 256u) ? t : (511u - t);

        // Squared as a cheap gamma correction, then scaled to 0..1023.
        uint32_t b2 = bright * bright;
        uint32_t bq = (b2 * 1023u + 32512u) / 65025u;
        for (uint8_t i = 0; i < 9; ++i) {
            uint32_t scaled = (static_cast<uint32_t>(base_[i]) * bq + 127u) / 255u;
            duty_[i] = static_cast<uint16_t>(scaled);
        }
    }

    template <>
    void Lighting<Board>::on_tick() {
        phase_ = (phase_ + 1) % kPhaseCount;
        uint8_t bit = phase_;

        // The low half of BSRR sets pins, the high half clears them.
        uint32_t set_a = 0, clr_a = 0, set_b = 0, clr_b = 0;
        for (uint8_t i = 0; i < 9; ++i) {
            bool on = (duty_[i] >> bit) & 1u;
            uint32_t mask = pins_[i].mask;
            if (pins_[i].port == GPIOA) {
                if (on) set_a |= mask;
                else    clr_a |= mask;
            } else {
                if (on) set_b |= mask;
                else    clr_b |= mask;
            }
        }
        GPIO_BSRR(GPIOA) = set_a | (clr_a << 16);
        GPIO_BSRR(GPIOB) = set_b | (clr_b << 16);

        // ARR = 0 stops the timer, so phase 0 lasts 2 ticks instead of 1. CNT is
        // cleared because a late ISR could leave it above the new ARR.
        uint32_t period = (1u << phase_);
        timer_set_period(TIM6, period - (phase_ == 0 ? 0u : 1u));
        TIM_CNT(TIM6) = 0;
    }

    template class Lighting<Board>;
} // namespace drivers

extern "C" void tim6_dac_isr() {
    // A plain write: read-modify-write could lose an update that comes in between.
    TIM_SR(TIM6) = static_cast<uint32_t>(~TIM_SR_UIF);
    if (auto* l = drivers::Lighting<board::G102>::instance_)
        l->on_tick();
}
