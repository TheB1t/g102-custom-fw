// Copyright (c) 2026 TheB1t
// SPDX-License-Identifier: MIT

#include <libopencm3/cm3/scb.h>
#include <libopencm3/stm32/rcc.h>
#include <libopencm3/stm32/spi.h>

#include "board.hpp"
#include "memory_map.h"
#include "udfu.h"
#include "platform/spi.hpp"
#include "platform/systick.hpp"
#include "platform/vectors.hpp"
#include "drivers/bcm_leds.hpp"
#include "drivers/breathing.hpp"
#include "drivers/buttons.hpp"
#include "drivers/encoder_quad.hpp"
#include "drivers/sensor_1855.hpp"
#include "services/usb_hid.hpp"

namespace {

    using Board = board::G102;

    // In the order of the HID button field.
    using MouseButtons = drivers::Buttons<Board::BtnLmb, Board::BtnRmb, Board::BtnScroll,
                                          Board::BtnMacro1, Board::BtnMacro2>;
    using DpiButton    = drivers::Buttons<Board::BtnDpi>;
    using Wheel        = drivers::QuadEncoder<Board::EncA, Board::EncB>;
    using SensorSpi    = platform::SoftCsSpi<Board::SensorSpi>;
    using Leds         = drivers::BcmLeds<Board::LedTimer,
                                          Board::Led1R, Board::Led1G, Board::Led1B,
                                          Board::Led2R, Board::Led2G, Board::Led2B,
                                          Board::Led3R, Board::Led3G, Board::Led3B>;

    // Same as the stock mouse, so the OS treats it the same way.
    constexpr services::UsbIdentity kUsbIdentity = {
        0x046d, 0xc092,
        { "Logitech", "G102/G203 LIGHTSYNC Gaming Mouse (CF)", "G102CFW0001" },
    };

    // 5 us per tick at 48 MHz, about 195 Hz refresh.
    constexpr uint16_t kLedPrescaler = 239;

    constexpr uint8_t kLedColors[Leds::kChannels] = {
        0xFF, 0x00, 0x00,
        0x00, 0xFF, 0x00,
        0x00, 0x00, 0xFF,
    };

    // Hold only DPI this long to reboot into DFU.
    constexpr uint32_t DPI_HOLD_MS = 3000u;

    Leds g_leds;

    [[noreturn]]
    void reboot_to_bootloader() {
        UDFU_REQUEST_SLOT(SRAM_END) = UDFU_REQUEST;
        scb_reset_system();
        __builtin_unreachable();
    }
} // namespace

// Board::LedTimer
extern "C" void tim6_dac_isr() {
    g_leds.on_timer_irq();
}

int main() {
    rcc_clock_setup_in_hsi48_out_48mhz();
    platform::remap_vectors(FLASH_FIRMWARE_BASE);

    SensorSpi spi;
    drivers::Sensor1855<SensorSpi> sensor{spi};
    Wheel wheel;
    drivers::Breathing<Leds> lighting{g_leds};
    services::UsbHidMouse usb;

    // Finish enumeration before anything that can block. A late usbd_poll() breaks
    // it: Linux reports "string descriptor 0 read error -71".
    platform::systick_init();
    usb.init(kUsbIdentity);
    while (!usb.configured())
        usb.poll();

    MouseButtons::init();
    DpiButton::init();
    wheel.init();
    lighting.set_levels(kLedColors);
    g_leds.init(kLedPrescaler);
    spi.init(SPI_CR1_BAUDRATE_FPCLK_DIV_32);   // 1.5 MHz
    sensor.init_start(platform::now_ms());

    uint32_t dpi_alone_since = platform::now_ms();
    uint8_t  last_buttons    = 0;
    uint8_t  combo_buttons   = 0;   // pressed while DPI was held

    while (true) {
        uint32_t now = platform::now_ms();

        usb.poll();
        wheel.poll();
        sensor.init_tick(now);
        lighting.tick(now);

        bool    dpi     = DpiButton::read();
        uint8_t buttons = MouseButtons::read();
        int8_t  ticks   = wheel.consume_ticks();

        // DPI is a modifier: the host does not see the wheel and the buttons that are used
        // with it. Such a button stays hidden until it is released.
        if (dpi)
            combo_buttons |= buttons & ~last_buttons;
        combo_buttons &= buttons;
        last_buttons   = buttons;

        usb.set_buttons(buttons & ~combo_buttons);
        if (!dpi)
            usb.add_wheel(ticks);

        int16_t sx = 0, sy = 0;
        if (sensor.ready())
            sensor.read_motion(sx, sy);
        // The sensor is rotated by 90 degrees, see docs/G102_BOARD.md.
        usb.add_motion(sy, static_cast<int16_t>(-sx));

        if (!dpi || combo_buttons != 0 || ticks != 0)
            dpi_alone_since = now;
        if (now - dpi_alone_since >= DPI_HOLD_MS)
            reboot_to_bootloader();
    }
}
