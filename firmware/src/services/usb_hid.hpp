// Copyright (c) 2026 TheB1t
// SPDX-License-Identifier: MIT

// USB HID mouse with 5 buttons, 16-bit X/Y and a wheel, and a DFU interface for plugins.
// libopencm3 callbacks have no user pointer, so only one instance can exist.
#pragma once

#include <cstdint>
#include <libopencm3/usb/usbd.h>
#include "services/plugin_dfu.hpp"

namespace services {

    struct UsbIdentity {
        uint16_t    vid;
        uint16_t    pid;
        const char* strings[3];   // manufacturer, product, serial number
    };

    class UsbHidMouse {
        public:
            explicit UsbHidMouse(PluginDfu& dfu) : dfu_(dfu) {}

            // identity must outlive this object.
            void init(const UsbIdentity& identity);

            // Handles USB and sends collected input when the endpoint is free.
            void poll();

            // Motion and wheel ticks add up until the next report. In suspend they are
            // dropped.
            void set_buttons(uint8_t buttons) { buttons_ = buttons & 0x1F; }
            void add_motion(int32_t dx, int32_t dy);
            void add_wheel(int32_t ticks);

            bool configured() const { return configured_; }

        private:
            static UsbHidMouse* instance_;

            void send_report();

            static void set_config_thunk(usbd_device* dev, uint16_t wValue);
            static enum usbd_request_return_codes control_request_thunk(
                usbd_device* dev, struct usb_setup_data* req,
                uint8_t** buf, uint16_t* len,
                void (**complete)(usbd_device*, struct usb_setup_data*));
            static enum usbd_request_return_codes dfu_request_thunk(
                usbd_device* dev, struct usb_setup_data* req,
                uint8_t** buf, uint16_t* len,
                void (**complete)(usbd_device*, struct usb_setup_data*));

            PluginDfu&   dfu_;
            usbd_device* usbd_ = nullptr;
            usb_device_descriptor dev_desc_{};
            uint8_t      ctrl_buf_[PluginDfu::kBlockSize]{};
            volatile bool configured_ = false;
            bool         suspended_   = false;

            uint8_t buttons_      = 0;
            uint8_t sent_buttons_ = 0;
            int32_t dx_           = 0;
            int32_t dy_           = 0;
            int32_t wheel_        = 0;
    };
} // namespace services
