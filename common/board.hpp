// Copyright (c) 2026 TheB1t
// SPDX-License-Identifier: MIT

// Pin map of the Logitech G102 LIGHTSYNC, PCB 210-002146 Rev.006.
// See docs/G102_BOARD.md.
#pragma once

#include <cstdint>
#include <libopencm3/stm32/gpio.h>
#include "platform/gpio.hpp"

namespace board {

    // The firmware leaves this value in the last word of SRAM to ask for DFU.
    // It survives a soft reset.
    constexpr uint32_t BOOT_MAGIC      = 0xB007F00Du;
    inline volatile uint32_t& boot_magic_slot() {
        return *reinterpret_cast<volatile uint32_t*>(0x20003FFCu);
    }

    constexpr uint32_t FLASH_BOOTLOADER_BASE = 0x08000000u;
    constexpr uint32_t FLASH_FIRMWARE_BASE   = 0x08004000u;
    constexpr uint32_t FLASH_FIRMWARE_END    = 0x08020000u;

    struct G102 {
        // Buttons, active low
        using BtnLmb    = platform::Pin<GPIOB, GPIO14>;
        using BtnRmb    = platform::Pin<GPIOB, GPIO12>;
        using BtnScroll = platform::Pin<GPIOB, GPIO13>;
        using BtnDpi    = platform::Pin<GPIOB, GPIO15>;
        using BtnMacro1 = platform::Pin<GPIOB, GPIO7>;   // side, back
        using BtnMacro2 = platform::Pin<GPIOB, GPIO6>;   // side, forward

        // Wheel encoder, common pin to GND
        using EncA      = platform::Pin<GPIOA, GPIO8>;
        using EncB      = platform::Pin<GPIOA, GPIO9>;

        // "1855" sensor on SPI1. CS is a plain GPIO.
        using SensorCs   = platform::Pin<GPIOA, GPIO15>;
        using SensorSck  = platform::Pin<GPIOB, GPIO3>;
        using SensorMiso = platform::Pin<GPIOB, GPIO4>;
        using SensorMosi = platform::Pin<GPIOB, GPIO5>;
        static constexpr uint8_t SensorSpiAf = GPIO_AF0;

        // RGB LEDs, left to right. HIGH = lit.
        using Led1R = platform::Pin<GPIOB, GPIO9>;
        using Led1G = platform::Pin<GPIOB, GPIO8>;
        using Led1B = platform::Pin<GPIOA, GPIO2>;
        using Led2R = platform::Pin<GPIOA, GPIO6>;
        using Led2G = platform::Pin<GPIOA, GPIO3>;
        using Led2B = platform::Pin<GPIOA, GPIO4>;
        using Led3R = platform::Pin<GPIOA, GPIO7>;
        using Led3G = platform::Pin<GPIOB, GPIO1>;
        using Led3B = platform::Pin<GPIOB, GPIO0>;
    };
} // namespace board
