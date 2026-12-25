// Copyright (c) 2026 TheB1t
// SPDX-License-Identifier: MIT

// What this firmware keeps in flash.
#pragma once

#include <cstdint>
#include "platform/flash.hpp"
#include "services/settings_store.hpp"

namespace app {

    struct LightingSlot {
        struct Data {
            uint8_t  mode;          // 0 = off, 1 = breathing
            uint8_t  brightness;    // 0..255
            uint8_t  r1, g1, b1;
            uint8_t  r2, g2, b2;
            uint8_t  r3, g3, b3;
            uint8_t  _reserved;
        };
        static constexpr Data kDefault{
            .mode = 1, .brightness = 255,
            .r1 = 255, .g1 = 0, .b1 = 0,
            .r2 = 0,   .g2 = 255, .b2 = 0,
            .r3 = 0,   .g3 = 0,   .b3 = 255,
            ._reserved = 0,
        };
    };

    struct DpiSlot {
        struct Data {
            uint16_t cpi[5];
            uint8_t  count;         // used entries
            uint8_t  active;        // index in cpi
            uint16_t _pad;
        };
        static constexpr Data kDefault{
            .cpi = { 800, 1600, 2400, 3200, 0 },
            .count = 4, .active = 1,
            ._pad = 0,
        };
    };

    // A DFU update normally does not reach the settings pages, so old data stays there.
    constexpr uint16_t kSettingsVersion = 1;

    using Settings = services::SettingsStore<kSettingsVersion, LightingSlot, DpiSlot>;

    // The pages reserved in firmware/link.ld.
    platform::flash::Region settings_region();
} // namespace app
