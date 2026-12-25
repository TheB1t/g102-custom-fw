// Copyright (c) 2026 TheB1t
// SPDX-License-Identifier: MIT

#include "app/settings.hpp"

extern "C" {
    extern uint32_t _settings_page_a;
    extern uint32_t _settings_page_sz;
}

// Nothing uses the settings yet. This keeps them compiling.
template class services::SettingsStore<app::kSettingsVersion, app::LightingSlot, app::DpiSlot>;

namespace app {

    platform::flash::Region settings_region() {
        return { reinterpret_cast<uint32_t>(&_settings_page_a),
                 2u * reinterpret_cast<uint32_t>(&_settings_page_sz) };
    }
} // namespace app
