# g102-custom-fw

Custom firmware for the Logitech G102/G203 LIGHTSYNC mouse (STM32F072CB).
It fully replaces the stock firmware: USB HID mouse, optical sensor, scroll
wheel and RGB lighting. The bootloader is [uDFU](https://github.com/TheB1t/uDFU).
Built on libopencm3.

![G102 PCB](docs/images/pcb_top.jpg)

## Status

| Part | State |
| --- | --- |
| USB HID mouse: 5 buttons, 16-bit X/Y, wheel | works |
| Optical sensor: motion and DPI | works |
| RGB: 3 LEDs, 10-bit BCM at about 195 Hz, breathing effect | works |
| USB DFU bootloader | uDFU |
| Settings in flash | written, not used yet |

Known issues:

- Sensor trim values are copied from my mouse. They should be read from the
  sensor at boot.

While DPI is held, the other buttons and the wheel do not reach the host. They are
for combinations.

Not done yet: the combinations, changing DPI with the DPI button, saved colors,
scroll acceleration.

## Build

Needs PlatformIO.

```bash
git submodule update --init
pio run -e bootloader -e firmware
```

The bootloader code for this mouse is in [hooks.cpp](bootloader/hooks.cpp), and its memory
layout is in [memory.ld](bootloader/memory.ld).

The result is in `.pio/build/<env>/firmware.{elf,bin}`.

## Flash

**The first time** you need an ST-Link and some soldering. Unlocking the MCU
erases the stock firmware. Without a dump made before that, there is no way
back. See [First flash over SWD](docs/G102_BOARD.md#first-flash-over-swd).

**After that** use USB:

1. Hold the DPI button while plugging the mouse in, or hold it for 3 seconds
   while the mouse is running.
2. The LEDs breathe red. The mouse is now `0483:df11`.
3. Run `./scripts/flash_firmware.sh`. The mouse reboots into the new firmware.

To leave DFU without flashing, press the forward side button.

The bootloader reports plain DFU 1.1. With ST's version number `dfu-util` sends
ST-specific requests and fails with `LIBUSB_ERROR_PIPE`.

## Boot

```mermaid
flowchart TD
    R([Reset]) --> M{DFU requested by the firmware?}
    M -- yes --> C[Clear the request] --> D[Stay in DFU]
    M -- no --> B{DPI button held?}
    B -- yes --> D
    B -- no --> V{Firmware complete and valid?}
    V -- no --> D
    V -- yes --> F[Jump to 0x08004000]
```

## Docs

- [G102_BOARD.md](docs/G102_BOARD.md): pins, memory map, first flash over SWD
- [SENSOR_1855.md](docs/SENSOR_1855.md): sensor protocol

## Legal

This is an independent reverse engineering project. It is not affiliated with,
endorsed by or connected to Logitech.

- My code is under the MIT License, see [LICENSE.md](LICENSE.md).
- The sensor protocol comes from logic analyzer captures of the SPI bus. The
  stock MCU firmware was not dumped or decompiled for this project and is not in
  this repo.
- [sensor_frames.h](firmware/src/sensor_frames.h) and [captures/](captures/) hold
  recorded SPI traffic of the stock firmware, byte for byte. That includes the
  patch it uploads into the sensor. It is here for interoperability and
  reproducibility only.
- The mouse uses Logitech's VID/PID (`046D:C092`) so that it looks like the stock
  one. It is not a USB-IF certified product. Personal and research use only.
- Links against [libopencm3](https://libopencm3.org/) (LGPL-3.0-or-later).

"Logitech", "G102", "G203" and "LIGHTSYNC" are trademarks of Logitech
International S.A., used for identification only.

**No warranty.** Custom firmware can brick your mouse. You are responsible for
anything you do with this code.
