// Copyright (c) 2026 TheB1t
// SPDX-License-Identifier: MIT

// Reads the mouse buttons. All of them are active low.
#pragma once

#include <cstdint>
#include "common/board.hpp"

namespace drivers {

    // Bits of the button field in the HID report.
    constexpr uint8_t BTN_LEFT    = 1u << 0;
    constexpr uint8_t BTN_RIGHT   = 1u << 1;
    constexpr uint8_t BTN_MIDDLE  = 1u << 2;
    constexpr uint8_t BTN_BACK    = 1u << 3;
    constexpr uint8_t BTN_FORWARD = 1u << 4;

    template <typename Board>
    class Buttons {
        public:
            static void init() {
                using namespace platform;

                enable_port_clock(Board::BtnLmb::port);
                Board::BtnLmb::setup_input_pullup();
                Board::BtnRmb::setup_input_pullup();
                Board::BtnScroll::setup_input_pullup();
                Board::BtnDpi::setup_input_pullup();
                Board::BtnMacro1::setup_input_pullup();
                Board::BtnMacro2::setup_input_pullup();
            }

            static uint8_t hid_bitmap() {
                uint8_t b = 0;
                if (!Board::BtnLmb::read())    b |= BTN_LEFT;
                if (!Board::BtnRmb::read())    b |= BTN_RIGHT;
                if (!Board::BtnScroll::read()) b |= BTN_MIDDLE;
                if (!Board::BtnMacro1::read()) b |= BTN_BACK;
                if (!Board::BtnMacro2::read()) b |= BTN_FORWARD;
                return b;
            }

            static bool dpi_pressed()    { return !Board::BtnDpi::read(); }
            static bool macro1_pressed() { return !Board::BtnMacro1::read(); }
            static bool macro2_pressed() { return !Board::BtnMacro2::read(); }
    };
} // namespace drivers
