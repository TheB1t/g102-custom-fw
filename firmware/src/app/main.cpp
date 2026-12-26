// Copyright (c) 2026 TheB1t
// SPDX-License-Identifier: MIT

#include <libopencm3/cm3/scb.h>
#include <libopencm3/stm32/rcc.h>
#include <libopencm3/stm32/spi.h>

#include "board.hpp"
#include "memory_map.h"
#include "udfu.h"
#include "app/plugin_api.hpp"
#include "platform/spi.hpp"
#include "platform/systick.hpp"
#include "platform/vectors.hpp"
#include "drivers/bcm_leds.hpp"
#include "drivers/breathing.hpp"
#include "drivers/buttons.hpp"
#include "drivers/encoder_quad.hpp"
#include "drivers/sensor_1855.hpp"
#include "services/plugin.hpp"
#include "services/plugin_dfu.hpp"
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

    // A click of DPI takes the next step. The sensor starts with the first one.
    constexpr uint32_t DPI_STEPS[] = { 400, 800, 1600, 3200 };

    // Shorter presses are contact bounce.
    constexpr uint32_t DPI_CLICK_MIN_MS = 20u;
    constexpr uint32_t DPI_CLICK_MAX_MS = 500u;

    // Hold only DPI this long to reboot into DFU.
    constexpr uint32_t DPI_HOLD_MS = 3000u;

    // Buttons to press while DPI is held, in the order of MouseButtons.
    constexpr uint8_t COMBO_ALLOW_PLUGIN  = 0x18;   // back and forward
    constexpr uint8_t COMBO_REMOVE_PLUGIN = 0x04;   // wheel

    constexpr uint32_t PLUGIN_ALLOW_MS = 30000u;

    Leds g_leds;

    // Squared as a cheap gamma correction.
    uint16_t led_duty(uint32_t level) {
        return static_cast<uint16_t>(level * level * Leds::kMaxDuty / (255u * 255u));
    }

    void show_plugin_leds() {
        for (uint8_t i = 0; i < 3; i++) {
            uint32_t rgb = app::g_output.leds[i];
            g_leds.set(3 * i,     led_duty(rgb >> 16 & 0xFF));
            g_leds.set(3 * i + 1, led_duty(rgb >> 8 & 0xFF));
            g_leds.set(3 * i + 2, led_duty(rgb & 0xFF));
        }
    }

    void blink(uint32_t now) {
        for (uint8_t i = 0; i < Leds::kChannels; i++)
            g_leds.set(i, now & 256 ? Leds::kMaxDuty / 4 : 0);
    }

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
    services::Plugin plugin = app::make_plugin();
    services::PluginDfu plugin_dfu{plugin};
    services::UsbHidMouse usb{plugin_dfu};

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

    uint32_t dpi_since     = 0;
    bool     last_dpi      = false;
    bool     dpi_alone     = false;     // nothing else was used since DPI was pressed
    uint8_t  dpi_step      = 0;
    uint8_t  last_buttons  = 0;
    uint8_t  combo_buttons = 0;         // pressed while DPI was held
    uint32_t allowed_since = 0;
    uint32_t last_step     = 0;

    plugin.start();

    while (true) {
        uint32_t now = platform::now_ms();

        usb.poll();
        wheel.poll();
        sensor.init_tick(now);

        bool    dpi     = DpiButton::read();
        uint8_t buttons = MouseButtons::read();
        int8_t  ticks   = wheel.consume_ticks();

        // DPI is a modifier: the host does not see the wheel and the buttons that are used
        // with it. Such a button stays hidden until it is released.
        uint8_t pressed = dpi ? buttons & ~last_buttons : 0;
        combo_buttons = (combo_buttons | pressed) & buttons;
        last_buttons  = buttons;

        if (pressed != 0 && combo_buttons == COMBO_ALLOW_PLUGIN) {
            plugin_dfu.allow(true);
            allowed_since = now;
        }
        if (pressed != 0 && combo_buttons == COMBO_REMOVE_PLUGIN)
            plugin.remove();
        if (now - allowed_since >= PLUGIN_ALLOW_MS)
            plugin_dfu.allow(false);

        int16_t sx = 0, sy = 0;
        if (sensor.ready())
            sensor.read_motion(sx, sy);
        // The sensor is rotated by 90 degrees, see docs/G102_BOARD.md.
        app::g_input.dx += sy;
        app::g_input.dy -= sx;
        app::g_input.buttons = buttons & ~combo_buttons;
        if (!dpi)
            app::g_input.wheel += ticks;

        // A plugin gets the input of a whole millisecond.
        if (!plugin.running() || now != last_step) {
            last_step = now;
            if (plugin.running())
                plugin.tick();

            usb.set_buttons(app::g_input.buttons);
            usb.add_motion(app::g_input.dx, app::g_input.dy);
            usb.add_wheel(app::g_input.wheel);
            app::g_input = {};
        }

        if (!plugin.running())
            app::g_output = {};
        if (app::g_output.dpi_used && sensor.ready()) {
            app::g_output.dpi_used = false;
            sensor.set_dpi(app::g_output.dpi);
        }

        if (plugin_dfu.allowed())
            blink(now);
        else if (app::g_output.leds_used)
            show_plugin_leds();
        else
            lighting.tick(now);

        if (dpi && !last_dpi) {
            dpi_since = now;
            dpi_alone = true;
        }
        if (combo_buttons != 0 || ticks != 0)
            dpi_alone = false;

        uint32_t dpi_ms = now - dpi_since;
        bool     click  = !dpi && last_dpi && dpi_alone &&
                          dpi_ms >= DPI_CLICK_MIN_MS && dpi_ms < DPI_CLICK_MAX_MS;
        if (click && sensor.ready()) {
            dpi_step = (dpi_step + 1) % (sizeof(DPI_STEPS) / sizeof(DPI_STEPS[0]));
            sensor.set_dpi(DPI_STEPS[dpi_step]);
        }
        if (dpi && dpi_alone && dpi_ms >= DPI_HOLD_MS)
            reboot_to_bootloader();
        last_dpi = dpi;
    }
}
