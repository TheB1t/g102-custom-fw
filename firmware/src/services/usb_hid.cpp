// Copyright (c) 2026 TheB1t
// SPDX-License-Identifier: MIT

#include <algorithm>
#include <libopencm3/usb/usbd.h>
#include <libopencm3/usb/hid.h>

#include "services/usb_hid.hpp"

namespace services {

    namespace {

        constexpr uint8_t  HID_EP_IN       = 0x81;
        constexpr uint16_t HID_REPORT_SIZE = 6;   // buttons, int16 x, int16 y, int8 wheel

        const struct usb_device_descriptor dev_desc = {
            .bLength            = USB_DT_DEVICE_SIZE,
            .bDescriptorType    = USB_DT_DEVICE,
            .bcdUSB             = 0x0200,
            .bDeviceClass       = 0,
            .bDeviceSubClass    = 0,
            .bDeviceProtocol    = 0,
            .bMaxPacketSize0    = 64,
            .idVendor           = 0,    // init() sets these two
            .idProduct          = 0,
            .bcdDevice          = 0x0100,
            .iManufacturer      = 1,
            .iProduct           = 2,
            .iSerialNumber      = 3,
            .bNumConfigurations = 1,
        };

        const uint8_t hid_report_descriptor[] = {
            0x05, 0x01,                    // Usage Page (Generic Desktop)
            0x09, 0x02,                    // Usage (Mouse)
            0xA1, 0x01,                    // Collection (Application)
            0x09, 0x01,                    //   Usage (Pointer)
            0xA1, 0x00,                    //   Collection (Physical)
            0x05, 0x09,                    //     Usage Page (Button)
            0x19, 0x01, 0x29, 0x05,        //     Usage Min 1, Usage Max 5
            0x15, 0x00, 0x25, 0x01,        //     Logical Min 0, Max 1
            0x95, 0x05, 0x75, 0x01,        //     Report Count 5, Size 1
            0x81, 0x02,                    //     Input (Data,Var,Abs)
            0x95, 0x01, 0x75, 0x03,        //     Report Count 1, Size 3
            0x81, 0x01,                    //     Input (Const), padding
            0x05, 0x01,                    //     Usage Page (Generic Desktop)
            0x09, 0x30, 0x09, 0x31,        //     Usage X, Usage Y
            0x16, 0x01, 0x80,              //     Logical Min -32767
            0x26, 0xFF, 0x7F,              //     Logical Max +32767
            0x75, 0x10, 0x95, 0x02,        //     Report Size 16, Count 2
            0x81, 0x06,                    //     Input (Data,Var,Rel)
            0x09, 0x38,                    //     Usage (Wheel)
            0x15, 0x81, 0x25, 0x7F,        //     Logical Min -127, Max +127
            0x75, 0x08, 0x95, 0x01,        //     Report Size 8, Count 1
            0x81, 0x06,                    //     Input (Data,Var,Rel)
            0xC0,                          //   End Collection (Physical)
            0xC0,                          // End Collection (Application)
        };

        const struct {
            struct usb_hid_descriptor hid;
            struct {
                uint8_t  bReportDescriptorType;
                uint16_t wDescriptorLength;
            } __attribute__((packed)) report_ref;
        } __attribute__((packed)) hid_function = {
            .hid = {
                .bLength         = sizeof(hid_function),
                .bDescriptorType = USB_DT_HID,
                .bcdHID          = 0x0110,
                .bCountryCode    = 0,
                .bNumDescriptors = 1,
            },
            .report_ref = {
                .bReportDescriptorType = USB_DT_REPORT,
                .wDescriptorLength     = sizeof(hid_report_descriptor),
            },
        };

        const struct usb_endpoint_descriptor hid_ep = {
            .bLength          = USB_DT_ENDPOINT_SIZE,
            .bDescriptorType  = USB_DT_ENDPOINT,
            .bEndpointAddress = HID_EP_IN,
            .bmAttributes     = USB_ENDPOINT_ATTR_INTERRUPT,
            .wMaxPacketSize   = HID_REPORT_SIZE,
            .bInterval        = 1,
            .extra            = nullptr,
            .extralen         = 0,
        };

        const struct usb_interface_descriptor iface = {
            USB_DT_INTERFACE_SIZE,  // bLength
            USB_DT_INTERFACE,       // bDescriptorType
            0,                      // bInterfaceNumber
            0,                      // bAlternateSetting
            1,                      // bNumEndpoints
            USB_CLASS_HID,          // bInterfaceClass
            0,                      // bInterfaceSubClass (not a boot mouse)
            0,                      // bInterfaceProtocol
            0,                      // iInterface
            &hid_ep,                // endpoint
            &hid_function,          // extra
            sizeof(hid_function),   // extralen
        };

        const struct usb_interface ifaces[] = {
            {
                nullptr,  // cur_altsetting
                1,        // num_altsetting
                nullptr,  // iface_assoc
                &iface,   // altsetting
            },
            { nullptr, 1, nullptr, &PluginDfu::kDescriptor },
        };

        const struct usb_config_descriptor cfg_desc = {
            .bLength             = USB_DT_CONFIGURATION_SIZE,
            .bDescriptorType     = USB_DT_CONFIGURATION,
            .wTotalLength        = 0,
            .bNumInterfaces      = 2,
            .bConfigurationValue = 1,
            .iConfiguration      = 0,
            .bmAttributes        = 0xA0,   // bus powered, remote wakeup
            .bMaxPower           = 50,     // 100 mA
            .interface           = ifaces,
        };
    } // namespace

    UsbHidMouse* UsbHidMouse::instance_ = nullptr;

    enum usbd_request_return_codes
    UsbHidMouse::control_request_thunk(usbd_device*,
                                       struct usb_setup_data* req,
                                       uint8_t** buf, uint16_t* len,
                                       void (**)(usbd_device*, struct usb_setup_data*))
    {
        if (req->bmRequestType != 0x81 ||
            req->bRequest      != USB_REQ_GET_DESCRIPTOR ||
            req->wValue        != 0x2200) {   // HID report descriptor
            return USBD_REQ_NEXT_CALLBACK;
        }
        *buf = const_cast<uint8_t*>(hid_report_descriptor);
        *len = sizeof(hid_report_descriptor);
        return USBD_REQ_HANDLED;
    }

    enum usbd_request_return_codes
    UsbHidMouse::dfu_request_thunk(usbd_device*,
                                   struct usb_setup_data* req,
                                   uint8_t** buf, uint16_t* len,
                                   void (**)(usbd_device*, struct usb_setup_data*))
    {
        return instance_->dfu_.request(*req, buf, len);
    }

    void UsbHidMouse::set_config_thunk(usbd_device* dev, uint16_t) {
        usbd_ep_setup(dev, HID_EP_IN, USB_ENDPOINT_ATTR_INTERRUPT,
                      HID_REPORT_SIZE, nullptr);
        usbd_register_control_callback(
            dev,
            USB_REQ_TYPE_STANDARD | USB_REQ_TYPE_INTERFACE,
            USB_REQ_TYPE_TYPE     | USB_REQ_TYPE_RECIPIENT,
            &UsbHidMouse::control_request_thunk);
        usbd_register_control_callback(
            dev,
            USB_REQ_TYPE_CLASS | USB_REQ_TYPE_INTERFACE,
            USB_REQ_TYPE_TYPE  | USB_REQ_TYPE_RECIPIENT,
            &UsbHidMouse::dfu_request_thunk);
        if (instance_)
            instance_->configured_ = true;
    }

    void UsbHidMouse::init(const UsbIdentity& identity) {
        instance_ = this;
        dev_desc_           = dev_desc;
        dev_desc_.idVendor  = identity.vid;
        dev_desc_.idProduct = identity.pid;
        usbd_ = usbd_init(
            &st_usbfs_v2_usb_driver,
            &dev_desc_, &cfg_desc,
            identity.strings, 3,
            ctrl_buf_, sizeof(ctrl_buf_));

        usbd_register_set_config_callback(usbd_, &UsbHidMouse::set_config_thunk);
        usbd_register_suspend_callback(usbd_, [] { instance_->suspended_ = true; });
        // The resume flag needs the low power mode of the USB block, so a start of frame
        // marks the end of suspend.
        usbd_register_sof_callback(usbd_, [] { instance_->suspended_ = false; });
    }

    void UsbHidMouse::poll() {
        usbd_poll(usbd_);
        if (configured_)
            send_report();
    }

    void UsbHidMouse::add_motion(int32_t dx, int32_t dy) {
        if (suspended_)
            return;

        dx_ += dx;
        dy_ += dy;
    }

    void UsbHidMouse::add_wheel(int32_t ticks) {
        if (!suspended_)
            wheel_ += ticks;
    }

    void UsbHidMouse::send_report() {
        if (buttons_ == sent_buttons_ && dx_ == 0 && dy_ == 0 && wheel_ == 0)
            return;

        int32_t dx    = std::clamp<int32_t>(dx_, -INT16_MAX, INT16_MAX);
        int32_t dy    = std::clamp<int32_t>(dy_, -INT16_MAX, INT16_MAX);
        int32_t wheel = std::clamp<int32_t>(wheel_, -INT8_MAX, INT8_MAX);

        uint8_t report[HID_REPORT_SIZE];
        report[0] = buttons_;
        report[1] = static_cast<uint8_t>(dx);
        report[2] = static_cast<uint8_t>(dx >> 8);
        report[3] = static_cast<uint8_t>(dy);
        report[4] = static_cast<uint8_t>(dy >> 8);
        report[5] = static_cast<uint8_t>(wheel);

        // 0 means that the previous report is still waiting for the host.
        if (usbd_ep_write_packet(usbd_, HID_EP_IN, report, sizeof(report)) == 0)
            return;

        sent_buttons_ = buttons_;
        dx_    -= dx;
        dy_    -= dy;
        wheel_ -= wheel;
    }
} // namespace services
