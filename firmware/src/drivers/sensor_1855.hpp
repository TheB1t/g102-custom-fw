// Copyright (c) 2026 TheB1t
// SPDX-License-Identifier: MIT

// Driver for the "1855" optical sensor. The protocol is in docs/SENSOR_1855.md.
#pragma once

#include <algorithm>
#include <cstdint>
#include "sensor_frames.h"

namespace drivers {

    // Spi needs frame(tx, rx, n): one transaction, rx can be null. The bus must be in mode 3.
    template <typename Spi>
    class Sensor1855 {
        public:
            explicit Sensor1855(Spi& spi) : spi_(spi) {}

            // Starts the init sequence, which takes about 0.3 s. Then call init_tick() on
            // every loop iteration. It blocks twice, for about 20 ms each time at 1.5 MHz.
            void init_start(uint32_t now_ms) {
                state_            = InitState::WaitVcc;
                state_started_ms_ = now_ms;
            }

            void init_tick(uint32_t now_ms) {
                switch (state_) {
                    case InitState::Idle:
                    case InitState::Ready:
                        return;

                    case InitState::WaitVcc:
                        if ((now_ms - state_started_ms_) < kVccSettleMs)
                            return;
                        state_ = InitState::Pass1;
                        return;

                    case InitState::Pass1:
                        send_init_frames();
                        state_            = InitState::WaitGap;
                        state_started_ms_ = now_ms;
                        return;

                    case InitState::WaitGap:
                        if ((now_ms - state_started_ms_) < kPassGapMs)
                            return;
                        state_ = InitState::Pass2;
                        return;

                    case InitState::Pass2:
                        send_init_frames();
                        state_ = InitState::SetDpi;
                        return;

                    case InitState::SetDpi:
                        set_dpi(kStartupDpi);
                        state_ = InitState::Ready;
                        return;
                }
            }

            bool ready() const { return state_ == InitState::Ready; }

            // Returns false if there is no valid data. dx and dy are 12-bit counts in
            // sensor axes, not mouse axes.
            bool read_motion(int16_t& dx, int16_t& dy) {
                // Chained read of 0x00, 0x05, 0x06 and 0x07. Each answer comes one byte
                // later: junk, status, dx low, dy low, high nibbles (dx in the upper one).
                static constexpr uint8_t req[] = { 0x80, 0x85, 0x86, 0x87, 0x80 };
                uint8_t resp[sizeof(req)];

                spi_.frame(req, resp, sizeof(req));

                if ((resp[1] & 0x80) == 0) {
                    dx = 0;
                    dy = 0;
                    return false;
                }

                dx = sign_extend_12(((resp[4] & 0xF0) << 4) | resp[2]);
                dy = sign_extend_12(((resp[4] & 0x0F) << 8) | resp[3]);
                return true;
            }

            // 50..8000 in steps of 50.
            void set_dpi(uint32_t dpi) {
                dpi = std::clamp<uint32_t>(dpi, 50, 8000);
                uint8_t code = static_cast<uint8_t>(dpi / 50 - 1);

                // Sends the whole 0x20-0x24 block from the init sequence again. In early
                // tests separate writes to 0x20 and 0x24 changed only X.
                const uint8_t block[] = {
                    0x20, code,     // X
                    0x21, 0xFA,
                    0x22, 0xC8,
                    0x23, 0x97,
                    0x24, code,     // Y
                };
                const uint8_t commit[] = { 0x02, 0x80 };
                spi_.frame(block,  nullptr, sizeof(block));
                spi_.frame(commit, nullptr, sizeof(commit));
            }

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

            static constexpr uint32_t kVccSettleMs = 100;
            static constexpr uint32_t kPassGapMs   = 166;
            static constexpr uint32_t kStartupDpi  = 400;

            static int16_t sign_extend_12(uint16_t v) {
                return static_cast<int16_t>((v & 0x0800) ? (v | 0xF000) : v);
            }

            template <uint32_t N>
            void send(const uint8_t (&frame)[N]) { spi_.frame(frame, nullptr, N); }

            // The recorded init sequence. It is sent twice: in early tests one pass gave no
            // motion data.
            void send_init_frames() {
                send(FRAME0);
                send(FRAME1);
                send(FRAME2);
                send(FRAME3);
                send(FRAME4);
                send(FRAME5);
                // FIXME: these are the trim values of one particular mouse. Read them from
                // the sensor instead, like the stock firmware does.
                send(FRAME6);
                send(FRAME7);
                send(FRAME8);
                send(FRAME9);
            }

            Spi&       spi_;
            InitState  state_            = InitState::Idle;
            uint32_t   state_started_ms_ = 0;
    };
} // namespace drivers
