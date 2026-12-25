// Copyright (c) 2026 TheB1t
// SPDX-License-Identifier: MIT

// Reads a group of active low buttons.
#pragma once

#include <cstdint>
#include "platform/gpio.hpp"

namespace drivers {

    template <typename... Pins>
    class Buttons {
        public:
            static_assert(sizeof...(Pins) <= 8, "read() returns 8 bits");

            static void init() {
                (platform::enable_port_clock(Pins::port), ...);
                (Pins::setup_input_pullup(), ...);
            }

            // Bit N is set while button N is pressed. Buttons are numbered in the order of
            // Pins.
            static uint8_t read() {
                uint8_t bits = 0;
                uint8_t bit  = 0;
                ((bits |= (Pins::read() ? 0u : 1u) << bit++), ...);
                return bits;
            }
    };
} // namespace drivers
