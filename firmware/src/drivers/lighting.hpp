// Copyright (c) 2026 TheB1t
// SPDX-License-Identifier: MIT

// Dims 3 RGB LEDs on 9 plain GPIOs with Binary Code Modulation: bit N of the duty is
// shown for 2^N timer ticks. This takes 10 interrupts per refresh instead of 1024.
#pragma once

#include <cstdint>

namespace drivers {

    template <typename Board>
    class Lighting {
        public:
            static constexpr uint8_t kLedCount = 3;

            void init();

            // LEDs are numbered from 1.
            void set(uint8_t led, uint8_t r, uint8_t g, uint8_t b);
            void off();

            // Breathing effect: set_base() sets the color, tick() changes the brightness.
            void set_base(uint8_t led, uint8_t r, uint8_t g, uint8_t b);
            void tick(uint32_t now_ms);

            // Timer interrupt handler.
            void on_tick();

            static Lighting* instance_;

        private:
            struct PinRef { uint32_t port; uint16_t mask; };
            static const PinRef pins_[9];

            // Written by tick(), read by the ISR. 16-bit accesses are atomic on M0.
            volatile uint16_t duty_[9] = {};

            volatile uint8_t phase_ = 0;

            uint8_t base_[9] = {};
            uint32_t last_breath_ms_ = 0;
    };
} // namespace drivers
