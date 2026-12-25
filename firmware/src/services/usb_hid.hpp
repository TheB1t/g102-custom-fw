// Copyright (c) 2026 TheB1t
// SPDX-License-Identifier: MIT

// USB HID mouse with 5 buttons, 16-bit X/Y and a wheel.
// libopencm3 callbacks have no user pointer, so only one instance can exist.
#pragma once

#include <cstdint>
#include <libopencm3/usb/usbd.h>

namespace services {

    struct UsbIdentity {
        uint16_t    vid;
        uint16_t    pid;
        const char* strings[3];   // manufacturer, product, serial number
    };

    class UsbHidMouse {
        public:
            // identity must outlive this object.
            void init(const UsbIdentity& identity);
            void poll();

            // Does nothing until the host has configured the device.
            void send_report(uint8_t buttons, int16_t dx, int16_t dy, int8_t wheel);

            bool configured() const { return configured_; }

        private:
            static UsbHidMouse* instance_;

            static void set_config_thunk(usbd_device* dev, uint16_t wValue);
            static enum usbd_request_return_codes control_request_thunk(
                usbd_device* dev, struct usb_setup_data* req,
                uint8_t** buf, uint16_t* len,
                void (**complete)(usbd_device*, struct usb_setup_data*));

            usbd_device* usbd_ = nullptr;
            usb_device_descriptor dev_desc_{};
            uint8_t      ctrl_buf_[128]{};
            volatile bool configured_ = false;
    };
} // namespace services
