// Copyright (c) 2026 TheB1t
// SPDX-License-Identifier: MIT

#include <algorithm>
#include "app/plugin_api.hpp"
#include "mouse.h"
#include "platform/systick.hpp"

extern "C" {
    extern uint32_t _plugin_slot;
    extern uint32_t _plugin_slot_size;
}

namespace app {

    Input  g_input;
    Output g_output;

    namespace {

        uint32_t buttons() { return g_input.buttons; }
        int32_t  dx()      { return g_input.dx; }
        int32_t  dy()      { return g_input.dy; }
        int32_t  wheel()   { return g_input.wheel; }

        void set_buttons(uint32_t buttons) { g_input.buttons = buttons; }

        // One report is the limit, the rest would keep the cursor moving later.
        void set_motion(int32_t dx, int32_t dy) {
            g_input.dx = std::clamp<int32_t>(dx, -INT16_MAX, INT16_MAX);
            g_input.dy = std::clamp<int32_t>(dy, -INT16_MAX, INT16_MAX);
        }

        void set_wheel(int32_t ticks) {
            g_input.wheel = std::clamp<int32_t>(ticks, -INT8_MAX, INT8_MAX);
        }

        uint32_t ms() { return platform::now_ms(); }

        void set_led(uint32_t led, uint32_t rgb) {
            if (led >= 3)
                return;

            g_output.leds_used = true;
            g_output.leds[led] = rgb;
        }

        void set_dpi(uint32_t code) {
            g_output.dpi_used = true;
            g_output.dpi      = static_cast<uint8_t>(code);
        }

#define ENTRY(ret, name, args) \
        reinterpret_cast<services::Plugin::Function>(static_cast<ret (*) args>(name)),

        const services::Plugin::Function kApi[] = { MOUSE_API(ENTRY) };
    } // namespace

    services::Plugin make_plugin() {
        return { { reinterpret_cast<uint32_t>(&_plugin_slot),
                   reinterpret_cast<uint32_t>(&_plugin_slot_size) },
                 kApi, sizeof(kApi) / sizeof(kApi[0]) };
    }
} // namespace app
