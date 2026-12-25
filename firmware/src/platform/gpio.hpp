// Copyright (c) 2026 TheB1t
// SPDX-License-Identifier: MIT

// GPIO pin as a type. Port and mask are known at compile time, so it costs the same as
// direct libopencm3 calls.
#pragma once

#include <cstdint>
#include <libopencm3/stm32/gpio.h>
#include <libopencm3/stm32/rcc.h>

namespace platform {

    template <uint32_t Port, uint16_t Mask>
    struct Pin {
        static constexpr uint32_t port = Port;
        static constexpr uint16_t mask = Mask;

        static void setup_input_pullup() {
            gpio_mode_setup(Port, GPIO_MODE_INPUT, GPIO_PUPD_PULLUP, Mask);
        }

        static void setup_output_pp(uint8_t speed = GPIO_OSPEED_HIGH) {
            gpio_mode_setup(Port, GPIO_MODE_OUTPUT, GPIO_PUPD_NONE, Mask);
            gpio_set_output_options(Port, GPIO_OTYPE_PP, speed, Mask);
        }

        static void setup_af(uint8_t af, uint8_t otype = GPIO_OTYPE_PP,
                             uint8_t speed = GPIO_OSPEED_HIGH)
        {
            gpio_mode_setup(Port, GPIO_MODE_AF, GPIO_PUPD_NONE, Mask);
            gpio_set_output_options(Port, otype, speed, Mask);
            gpio_set_af(Port, af, Mask);
        }

        static bool read()  { return gpio_get(Port, Mask) != 0; }
        static void set()   { gpio_set(Port, Mask); }
        static void clear() { gpio_clear(Port, Mask); }

        // One BSRR write: the low half sets pins, the high half clears them.
        static void write(bool v) { GPIO_BSRR(Port) = v ? Mask : (uint32_t{Mask} << 16); }
    };

    inline void enable_port_clock(uint32_t port) {
        switch (port) {
            case GPIOA: rcc_periph_clock_enable(RCC_GPIOA); break;
            case GPIOB: rcc_periph_clock_enable(RCC_GPIOB); break;
            case GPIOC: rcc_periph_clock_enable(RCC_GPIOC); break;
            case GPIOD: rcc_periph_clock_enable(RCC_GPIOD); break;
            case GPIOF: rcc_periph_clock_enable(RCC_GPIOF); break;
            default: break;
        }
    }
} // namespace platform
