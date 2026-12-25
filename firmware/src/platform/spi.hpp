// Copyright (c) 2026 TheB1t
// SPDX-License-Identifier: MIT

// SPI master with a software chip select.
#pragma once

#include <cstdint>
#include <libopencm3/stm32/rcc.h>
#include <libopencm3/stm32/spi.h>
#include "platform/gpio.hpp"

namespace platform {

    // Rough busy wait, n is not in any time unit.
    inline void nop_delay(volatile uint32_t n) {
        while (n--)
            __asm__ volatile ("nop");
    }

    // Wiring describes the bus: kBase, kClock, kReset, kPinAf and the pins Cs, Sck, Miso,
    // Mosi. CsDelay is the pause before, after and between transactions, in nop_delay()
    // loops.
    template <typename Wiring, uint32_t CsDelay = 200>
    class SoftCsSpi {
        public:
            // Mode 3, 8 bits. baudrate is one of SPI_CR1_BAUDRATE_FPCLK_DIV_*.
            void init(uint32_t baudrate) {
                enable_port_clock(Wiring::Cs::port);
                enable_port_clock(Wiring::Sck::port);
                enable_port_clock(Wiring::Miso::port);
                enable_port_clock(Wiring::Mosi::port);
                rcc_periph_clock_enable(Wiring::kClock);

                Wiring::Cs::setup_output_pp();
                Wiring::Cs::set();
                Wiring::Sck::setup_af(Wiring::kPinAf);
                Wiring::Miso::setup_af(Wiring::kPinAf);
                Wiring::Mosi::setup_af(Wiring::kPinAf);

                rcc_periph_reset_pulse(Wiring::kReset);
                spi_init_master(
                    Wiring::kBase,
                    baudrate,
                    SPI_CR1_CPOL_CLK_TO_1_WHEN_IDLE,
                    SPI_CR1_CPHA_CLK_TRANSITION_2,
                    SPI_CR1_MSBFIRST);
                spi_set_data_size(Wiring::kBase, SPI_CR2_DS_8BIT);
                spi_fifo_reception_threshold_8bit(Wiring::kBase);
                spi_set_full_duplex_mode(Wiring::kBase);
                spi_enable_software_slave_management(Wiring::kBase);
                spi_set_nss_high(Wiring::kBase);
                spi_enable(Wiring::kBase);
            }

            // One transaction with CS low from start to end. rx can be null.
            void frame(const uint8_t* tx, uint8_t* rx, uint32_t n) {
                Wiring::Cs::clear();
                nop_delay(CsDelay);
                for (uint32_t i = 0; i < n; i++) {
                    spi_send8(Wiring::kBase, tx[i]);
                    uint8_t r = spi_read8(Wiring::kBase);
                    if (rx)
                        rx[i] = r;
                }
                nop_delay(CsDelay);
                Wiring::Cs::set();
                nop_delay(CsDelay);
            }
    };
} // namespace platform
