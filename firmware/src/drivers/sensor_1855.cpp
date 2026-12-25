// Copyright (c) 2026 TheB1t
// SPDX-License-Identifier: MIT

#include <libopencm3/stm32/rcc.h>
#include <libopencm3/stm32/gpio.h>
#include <libopencm3/stm32/spi.h>

#include "board.hpp"
#include "platform/gpio.hpp"
#include "platform/spi.hpp"
#include "platform/systick.hpp"
#include "drivers/sensor_1855.hpp"
#include "sensor_frames.h"

namespace drivers {

    namespace {

        // The recorded init sequence. It is sent twice: in early tests one pass gave no
        // motion data.
        // FIXME: FRAME6 holds the trim values of one particular mouse. Read them from the
        // sensor instead, like the stock firmware does.
        constexpr const uint8_t * const kFrames[10] = {
            FRAME0, FRAME1, FRAME2, FRAME3, FRAME4,
            FRAME5, FRAME6, FRAME7, FRAME8, FRAME9,
        };
        constexpr uint32_t kFrameSizes[10] = {
            sizeof(FRAME0), sizeof(FRAME1), sizeof(FRAME2), sizeof(FRAME3), sizeof(FRAME4),
            sizeof(FRAME5), sizeof(FRAME6), sizeof(FRAME7), sizeof(FRAME8), sizeof(FRAME9),
        };
    } // namespace

    template <typename Board, typename Spi>
    void Sensor1855<Board, Spi>::init_start() {
        using namespace platform;

        enable_port_clock(Board::SensorCs::port);
        enable_port_clock(Board::SensorSck::port);
        rcc_periph_clock_enable(RCC_SPI1);

        Board::SensorCs::setup_output_pp();
        Board::SensorCs::set();

        Board::SensorSck::setup_af(Board::SensorSpiAf);
        Board::SensorMiso::setup_af(Board::SensorSpiAf);
        Board::SensorMosi::setup_af(Board::SensorSpiAf);

        spi_.init_mode3_1p5mhz();

        state_            = InitState::WaitVcc;
        state_started_ms_ = now_ms();
    }

    template <typename Board, typename Spi>
    void Sensor1855<Board, Spi>::init_tick(uint32_t now) {
        using namespace platform;

        switch (state_) {
            case InitState::Idle:
            case InitState::Ready:
                return;

            case InitState::WaitVcc:
                if ((now - state_started_ms_) < kVccSettleMs)
                    return;
                state_ = InitState::Pass1;
                return;

            case InitState::Pass1:
                for (int i = 0; i < 10; i++)
                    spi_.frame(kFrames[i], nullptr, kFrameSizes[i]);
                state_            = InitState::WaitGap;
                state_started_ms_ = now;
                return;

            case InitState::WaitGap:
                if ((now - state_started_ms_) < kPassGapMs)
                    return;
                state_ = InitState::Pass2;
                return;

            case InitState::Pass2:
                for (int i = 0; i < 10; i++)
                    spi_.frame(kFrames[i], nullptr, kFrameSizes[i]);
                state_ = InitState::SetDpi;
                return;

            case InitState::SetDpi:
                set_dpi(0x08);
                state_ = InitState::Ready;
                return;
        }
    }

    template <typename Board, typename Spi>
    bool Sensor1855<Board, Spi>::read_motion(int16_t& dx, int16_t& dy) {
        // Chained read of 0x00, 0x05, 0x06 and 0x07. Each answer comes one byte later:
        // junk, status, dx low, dy low, high nibbles (dx in the upper one).
        static constexpr uint8_t req[kMotionLen] = { 0x80, 0x85, 0x86, 0x87, 0x80 };
        uint8_t resp[kMotionLen];

        spi_.frame(req, resp, kMotionLen);

        if ((resp[1] & 0x80) == 0) {
            dx = 0;
            dy = 0;
            return false;
        }

        uint8_t dxL = resp[2], dyL = resp[3], dxyH = resp[4];
        int16_t rx = static_cast<int16_t>((static_cast<uint16_t>(dxyH & 0xF0) << 4) | dxL);
        int16_t ry = static_cast<int16_t>((static_cast<uint16_t>(dxyH & 0x0F) << 8) | dyL);
        // Sign-extend from 12 bits.
        if (rx & 0x0800) rx |= static_cast<int16_t>(0xF000);
        if (ry & 0x0800) ry |= static_cast<int16_t>(0xF000);

        dx = rx;
        dy = ry;
        return true;
    }

    template <typename Board, typename Spi>
    void Sensor1855<Board, Spi>::set_dpi(uint8_t code) {
        // Sends the whole 0x20-0x24 block from the init sequence again. In early tests
        // separate writes to 0x20 and 0x24 changed only X.
        const uint8_t tx_dpi[10] = {
            0x20, code,     // X
            0x21, 0xFA,
            0x22, 0xC8,
            0x23, 0x97,
            0x24, code,     // Y
        };
        const uint8_t tx_commit[2] = { 0x02, 0x80 };
        spi_.frame(tx_dpi,    nullptr, sizeof(tx_dpi));
        spi_.frame(tx_commit, nullptr, sizeof(tx_commit));
    }

    template class Sensor1855<board::G102,
        platform::SoftCsSpiBus<board::G102::SensorCs>>;
} // namespace drivers
