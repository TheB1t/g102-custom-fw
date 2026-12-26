// Copyright (c) 2026 TheB1t
// SPDX-License-Identifier: MIT

#include "services/plugin_dfu.hpp"

namespace services {

    namespace {

        const struct usb_dfu_descriptor dfu_function = {
            .bLength         = sizeof(struct usb_dfu_descriptor),
            .bDescriptorType = DFU_FUNCTIONAL,
            .bmAttributes    = USB_DFU_CAN_DOWNLOAD | USB_DFU_MANIFEST_TOLERANT,
            .wDetachTimeout  = 0,
            .wTransferSize   = PluginDfu::kBlockSize,
            .bcdDFUVersion   = 0x0110,
        };
    } // namespace

    const struct usb_interface_descriptor PluginDfu::kDescriptor = {
        USB_DT_INTERFACE_SIZE,  // bLength
        USB_DT_INTERFACE,       // bDescriptorType
        kInterface,             // bInterfaceNumber
        0,                      // bAlternateSetting
        0,                      // bNumEndpoints
        0xFE,                   // bInterfaceClass, application specific
        1,                      // bInterfaceSubClass, DFU
        2,                      // bInterfaceProtocol, DFU mode
        0,                      // iInterface
        nullptr,                // endpoint
        &dfu_function,          // extra
        sizeof(dfu_function),   // extralen
    };

    void PluginDfu::fail(enum dfu_status status) {
        state_  = STATE_DFU_ERROR;
        status_ = status;
    }

    // The host gets the result with the next GETSTATUS.
    void PluginDfu::download(uint32_t block, const uint8_t* data, uint32_t len) {
        if (!allowed_)
            return fail(DFU_STATUS_ERR_VENDOR);

        if (len != 0) {
            state_ = STATE_DFU_DNLOAD_IDLE;
            if (!plugin_.write(block * kBlockSize, data, len))
                fail(DFU_STATUS_ERR_WRITE);
            return;
        }

        // An empty block ends the download.
        allowed_ = false;
        state_   = STATE_DFU_IDLE;
        if (!plugin_.start())
            fail(DFU_STATUS_ERR_FILE);
    }

    enum usbd_request_return_codes
    PluginDfu::request(const struct usb_setup_data& req, uint8_t** buf, uint16_t* len) {
        if (req.wIndex != kInterface)
            return USBD_REQ_NOTSUPP;

        switch (req.bRequest) {
            case DFU_DNLOAD:
                if (state_ == STATE_DFU_ERROR)
                    return USBD_REQ_NOTSUPP;
                download(req.wValue, *buf, *len);
                return USBD_REQ_HANDLED;

            case DFU_GETSTATUS:
                reply_[0] = status_;
                reply_[4] = state_;
                *buf = reply_;
                *len = sizeof(reply_);
                return USBD_REQ_HANDLED;

            case DFU_GETSTATE:
                *buf = &reply_[4];
                *len = 1;
                reply_[4] = state_;
                return USBD_REQ_HANDLED;

            case DFU_CLRSTATUS:
            case DFU_ABORT:
                state_  = STATE_DFU_IDLE;
                status_ = DFU_STATUS_OK;
                return USBD_REQ_HANDLED;

            default:
                return USBD_REQ_NOTSUPP;
        }
    }
} // namespace services
