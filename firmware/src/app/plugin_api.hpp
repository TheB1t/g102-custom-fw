// Copyright (c) 2026 TheB1t
// SPDX-License-Identifier: MIT

// The mouse as a plugin sees it, see plugins/mouse.h.
#pragma once

#include <cstdint>
#include "services/plugin.hpp"

namespace app {

    // Input of one step. A plugin can change it before it goes to the host.
    struct Input {
        uint32_t buttons = 0;
        int32_t  dx      = 0;
        int32_t  dy      = 0;
        int32_t  wheel   = 0;
    };

    // Requests of a plugin. The main loop carries them out.
    struct Output {
        bool     leds_used = false;
        uint32_t leds[3]   = {};    // 0xRRGGBB
        bool     dpi_used  = false;
        uint32_t dpi       = 0;
    };

    extern Input  g_input;
    extern Output g_output;

    // The slot is reserved in firmware/link.ld.
    services::Plugin make_plugin();
} // namespace app
