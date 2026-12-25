// Copyright (c) 2026 TheB1t
// SPDX-License-Identifier: MIT

// Pin map of the Logitech G102 LIGHTSYNC, PCB 210-002146 Rev.006.
// See docs/G102_BOARD.md.
#pragma once

#include <cstdint>
#include <libopencm3/cm3/nvic.h>
#include <libopencm3/stm32/gpio.h>
#include <libopencm3/stm32/rcc.h>
#include <libopencm3/stm32/spi.h>
#include <libopencm3/stm32/timer.h>
#include "platform/gpio.hpp"
#include "platform/timer.hpp"

namespace board {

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

        // Wiring of the "1855" sensor for platform::SoftCsSpi
        struct SensorSpi {
            static constexpr uint32_t         kBase  = SPI1;
            static constexpr rcc_periph_clken kClock = RCC_SPI1;
            static constexpr rcc_periph_rst   kReset = RST_SPI1;
            static constexpr uint8_t          kPinAf = GPIO_AF0;

            using Cs   = platform::Pin<GPIOA, GPIO15>;
            using Sck  = platform::Pin<GPIOB, GPIO3>;
            using Miso = platform::Pin<GPIOB, GPIO4>;
            using Mosi = platform::Pin<GPIOB, GPIO5>;
        };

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
        using LedTimer = platform::IrqTimer<TIM6, RCC_TIM6, NVIC_TIM6_DAC_IRQ>;
    };
} // namespace board
