// Copyright (c) 2026 TheB1t
// SPDX-License-Identifier: MIT

// USB DFU interface that takes a plugin from dfu-util, one for each allow().
#pragma once

#include <cstdint>
#include <libopencm3/usb/dfu.h>
#include <libopencm3/usb/usbd.h>
#include "services/plugin.hpp"

namespace services {

    class PluginDfu {
        public:
            static constexpr uint8_t  kInterface = 1;
            static constexpr uint16_t kBlockSize = 128;

            static const struct usb_interface_descriptor kDescriptor;

            explicit PluginDfu(Plugin& plugin) : plugin_(plugin) {}

            void allow(bool on) { allowed_ = on; }
            bool allowed() const { return allowed_; }

            enum usbd_request_return_codes request(const struct usb_setup_data& req,
                                                   uint8_t** buf, uint16_t* len);

        private:
            void download(uint32_t block, const uint8_t* data, uint32_t len);
            void fail(enum dfu_status status);

            Plugin&         plugin_;
            bool            allowed_ = false;
            enum dfu_state  state_   = STATE_DFU_IDLE;
            enum dfu_status status_  = DFU_STATUS_OK;
            uint8_t         reply_[6] = {};
    };
} // namespace services
