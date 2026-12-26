// Copyright (c) 2026 TheB1t
// SPDX-License-Identifier: MIT

// Runs one plugin from flash. scripts/build_plugin.py builds plugins for a fixed address,
// with checks of memory access, loops and stack inside.
#pragma once

#include <cstdint>
#include "platform/flash.hpp"

namespace services {

    class Plugin {
        public:
            using Function = void (*)();

            // api is the table of functions that a plugin can call.
            Plugin(platform::flash::Region slot, const Function* api, uint32_t api_count)
                : slot_(slot), api_(api), api_count_(api_count) {}

            // Returns false if the slot has no valid plugin for this firmware.
            bool start();

            // Runs one step. A plugin that fails a check is stopped.
            void tick();

            bool running() const { return running_; }

            // Writes a part of a new plugin, in order from offset 0. The old one stops.
            bool write(uint32_t offset, const uint8_t* data, uint32_t len);
            void remove();

        private:
            // Written by scripts/build_plugin.py.
            struct Header {
                uint32_t magic;
                uint32_t api_count;     // functions that the plugin needs
                uint32_t size;
                uint32_t crc;           // of everything after this field
                void     (*init)(const Function* api, void (*trap)());
                void     (*tick)();
            };

            static constexpr uint32_t kMagic = 0x47554C50u;     // "PLUG"

            const Header& header() const { return *reinterpret_cast<const Header*>(slot_.base); }
            bool valid() const;

            platform::flash::Region slot_;
            const Function* api_;
            uint32_t        api_count_;
            bool            running_ = false;
    };
} // namespace services
