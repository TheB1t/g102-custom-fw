// Copyright (c) 2026 TheB1t
// SPDX-License-Identifier: MIT

// Quadrature decoder for a mechanical scroll wheel.
// One detent is 4 edges and gives 2 ticks, like the stock firmware.
#pragma once

#include <cstdint>
#include "platform/gpio.hpp"

namespace drivers {

    template <typename PinA, typename PinB>
    class QuadEncoder {
        public:
            void init() {
                using namespace platform;

                enable_port_clock(PinA::port);
                enable_port_clock(PinB::port);
                PinA::setup_input_pullup();
                PinB::setup_input_pullup();
                last_  = phase();
                accum_ = 0;
                ticks_ = 0;
            }

            // Call at 1 kHz or faster, or edges get lost.
            void poll() {
                uint8_t now = phase();
                if (now == last_)
                    return;

                // Indexed by (old << 2) | new. Impossible transitions count as 0.
                static constexpr int8_t kStep[16] = {
                     0, -1, +1,  0,
                    +1,  0,  0, -1,
                    -1,  0,  0, +1,
                     0, +1, -1,  0,
                };
                int8_t d = kStep[(last_ << 2) | now];
                last_ = now;

                accum_ = static_cast<int8_t>(accum_ + d);
                // Keep the remainder, so a turn back inside a detent is not lost.
                while (accum_ >= +2) { emit(+1); accum_ = static_cast<int8_t>(accum_ - 2); }
                while (accum_ <= -2) { emit(-1); accum_ = static_cast<int8_t>(accum_ + 2); }
            }

            // Returns the ticks since the last call.
            int8_t consume_ticks() {
                int8_t t = ticks_;
                ticks_ = 0;
                return t;
            }

        private:
            static uint8_t phase() {
                return (PinA::read() ? 1 : 0) | (PinB::read() ? 2 : 0);
            }

            void emit(int8_t step) {
                int16_t next = static_cast<int16_t>(ticks_) + step;
                if (next > +127)
                    next = +127;
                if (next < -127)
                    next = -127;
                ticks_ = static_cast<int8_t>(next);
            }

            uint8_t last_   = 0;
            int8_t  accum_  = 0;
            int8_t  ticks_  = 0;
    };
} // namespace drivers
