// Copyright (c) 2026 TheB1t
// SPDX-License-Identifier: MIT

// Driver for the "1855" optical sensor. The protocol is in docs/SENSOR_1855.md.
#pragma once

#include <cstdint>

namespace drivers {

    template <typename Board, typename Spi>
    class Sensor1855 {
        public:
            explicit Sensor1855(Spi& spi) : spi_(spi) {}

            // Starts the init sequence, which takes about 0.3 s. Then call init_tick() on
            // every loop iteration. It blocks twice, for about 20 ms each time.
            void init_start();
            void init_tick(uint32_t now_ms);

            bool ready() const { return state_ == InitState::Ready; }

            // Returns false if there is no valid data. dx and dy are 12-bit counts in
            // sensor axes, not mouse axes.
            bool read_motion(int16_t& dx, int16_t& dy);

            // Raw register value. The scale is not linear.
            void set_dpi(uint8_t code);

        private:
            enum class InitState : uint8_t {
                Idle,
                WaitVcc,
                Pass1,
                WaitGap,
                Pass2,
                SetDpi,
                Ready,
            };

            static constexpr uint32_t kMotionLen = 5;
            static constexpr uint32_t kVccSettleMs = 100;
            static constexpr uint32_t kPassGapMs   = 166;

            Spi&       spi_;
            InitState  state_      = InitState::Idle;
            uint32_t   state_started_ms_ = 0;
    };
} // namespace drivers
