// Copyright (c) 2026 TheB1t
// SPDX-License-Identifier: MIT

// Dims LEDs on plain GPIOs with Binary Code Modulation: bit N of the duty is shown for
// 2^N timer ticks. This takes 10 interrupts per refresh instead of 1024.
#pragma once

#include <cstdint>
#include "platform/gpio.hpp"

namespace drivers {

    // Timer is a platform::IrqTimer. Its interrupt handler must call on_timer_irq().
    // Channels are numbered in the order of Pins, HIGH = lit.
    template <typename Timer, typename... Pins>
    class BcmLeds {
        public:
            static constexpr uint8_t  kChannels = sizeof...(Pins);
            static constexpr uint8_t  kBits     = 10;
            static constexpr uint16_t kMaxDuty  = (1u << kBits) - 1u;

            // A refresh takes 1024 timer ticks.
            void init(uint16_t prescaler) {
                (platform::enable_port_clock(Pins::port), ...);
                (Pins::setup_output_pp(), ...);
                (Pins::clear(), ...);
                Timer::start(prescaler, 511);   // the ISR sets the real period
            }

            // duty is 0..kMaxDuty.
            void set(uint8_t channel, uint16_t duty) {
                if (channel < kChannels)
                    duty_[channel] = duty;
            }

            void on_timer_irq() {
                Timer::clear_irq();
                phase_ = (phase_ + 1) % kBits;

                uint8_t i = 0;
                (Pins::write((duty_[i++] >> phase_) & 1u), ...);

                // A period of 0 stops the timer, so phase 0 lasts 2 ticks instead of 1.
                Timer::restart(phase_ == 0 ? 1u : (1u << phase_) - 1u);
            }

        private:
            // Written by set(), read by the ISR. 16-bit accesses are atomic on M0.
            volatile uint16_t duty_[kChannels] = {};
            uint8_t           phase_ = 0;
    };
} // namespace drivers
