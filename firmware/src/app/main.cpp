// Copyright (c) 2026 TheB1t
// SPDX-License-Identifier: MIT

#include <cstring>
#include <libopencm3/cm3/scb.h>
#include <libopencm3/stm32/rcc.h>
#include <libopencm3/stm32/syscfg.h>

#include "board.hpp"
#include "platform/spi.hpp"
#include "platform/systick.hpp"
#include "drivers/buttons.hpp"
#include "drivers/encoder_quad.hpp"
#include "drivers/lighting.hpp"
#include "drivers/sensor_1855.hpp"
#include "services/usb_hid.hpp"

namespace {

    // Hold DPI this long to reboot into DFU.
    constexpr uint32_t DPI_HOLD_MS = 3000u;

    // Waits for the DPI button to be released first.
    [[noreturn]]
    void reboot_to_bootloader() {
        board::boot_magic_slot() = board::BOOT_MAGIC;
        while (drivers::Buttons<board::G102>::dpi_pressed()) { }
        scb_reset_system();
        __builtin_unreachable();
    }

    // Cortex-M0 has no VTOR and always takes vectors from address 0. Copy ours to
    // the start of SRAM and map SRAM there.
    alignas(256) __attribute__((section(".vectors_sram"), used))
    uint32_t g_vectors_sram[48];

    void remap_vectors_to_sram() {
        std::memcpy(g_vectors_sram,
                    reinterpret_cast<const void*>(board::FLASH_FIRMWARE_BASE),
                    sizeof(g_vectors_sram));
        rcc_periph_clock_enable(RCC_SYSCFG_COMP);
        SYSCFG_CFGR1 = (SYSCFG_CFGR1 & ~SYSCFG_CFGR1_MEM_MODE) |
                       SYSCFG_CFGR1_MEM_MODE_SRAM;
    }
} // namespace

int main() {
    rcc_clock_setup_in_hsi48_out_48mhz();
    remap_vectors_to_sram();

    using Board = board::G102;
    using SpiBus = platform::SoftCsSpiBus<Board::SensorCs>;

    SpiBus spi{SPI1};
    drivers::Sensor1855<Board, SpiBus> sensor{spi};
    drivers::QuadEncoder<Board> encoder;
    drivers::Lighting<Board> lighting;
    services::UsbHidMouse usb;

    // Finish enumeration before anything that can block. A late usbd_poll() breaks
    // it: Linux reports "string descriptor 0 read error -71".
    platform::systick_init();
    usb.init();
    while (!usb.configured())
        usb.poll();

    drivers::Buttons<Board>::init();
    encoder.init();
    lighting.init();
    lighting.set_base(1, 0xFF, 0x00, 0x00);
    lighting.set_base(2, 0x00, 0xFF, 0x00);
    lighting.set_base(3, 0x00, 0x00, 0xFF);
    sensor.init_start();

    uint32_t dpi_pressed_since = 0;
    bool     dpi_was_pressed   = false;
    uint8_t  last_buttons      = 0xFF;

    while (true) {
        uint32_t now = platform::now_ms();

        usb.poll();
        encoder.poll();
        sensor.init_tick(now);
        lighting.tick(now);

        uint8_t buttons = drivers::Buttons<Board>::hid_bitmap();
        int8_t  wheel   = encoder.consume_ticks();

        int16_t sx = 0, sy = 0;
        if (sensor.ready())
            sensor.read_motion(sx, sy);
        // The sensor is rotated by 90 degrees, see docs/G102_BOARD.md.
        int16_t dx = sy;
        int16_t dy = static_cast<int16_t>(-sx);

        if (buttons != last_buttons || wheel != 0 || dx != 0 || dy != 0) {
            usb.send_report(buttons, dx, dy, wheel);
            last_buttons = buttons;
        }

        bool dpi = drivers::Buttons<Board>::dpi_pressed();
        if (dpi && !dpi_was_pressed)
            dpi_pressed_since = now;
        if (dpi && (now - dpi_pressed_since) >= DPI_HOLD_MS)
            reboot_to_bootloader();

        dpi_was_pressed = dpi;
    }
}
