// Copyright (c) 2026 TheB1t
// SPDX-License-Identifier: MIT

// Breathing effect: all channels follow one brightness wave.
#pragma once

#include <cstdint>

namespace drivers {

    // Leds needs kChannels, kMaxDuty and set(channel, duty).
    template <typename Leds>
    class Breathing {
        public:
            explicit Breathing(Leds& leds) : leds_(leds) {}

            // Peak brightness of each channel, 0..255.
            void set_levels(const uint8_t (&levels)[Leds::kChannels]) {
                for (uint8_t i = 0; i < Leds::kChannels; ++i)
                    levels_[i] = levels[i];
            }

            void tick(uint32_t now_ms) {
                // 512 steps of 8 ms, about 4 s per breath.
                if ((now_ms - last_step_ms_) < 8u)
                    return;
                last_step_ms_ = now_ms;

                uint32_t t      = (now_ms >> 3) & 0x1FFu;
                uint32_t bright = (t < 256u) ? t : (511u - t);

                // Squared as a cheap gamma correction.
                constexpr uint32_t kMax = 255u * 255u;
                uint32_t duty = (bright * bright * Leds::kMaxDuty + kMax / 2u) / kMax;
                for (uint8_t i = 0; i < Leds::kChannels; ++i)
                    leds_.set(i, static_cast<uint16_t>((levels_[i] * duty + 127u) / 255u));
            }

        private:
            Leds&    leds_;
            uint8_t  levels_[Leds::kChannels] = {};
            uint32_t last_step_ms_ = 0;
    };
} // namespace drivers
