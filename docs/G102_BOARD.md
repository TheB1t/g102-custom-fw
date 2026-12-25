# G102 board

Logitech PCB `210-002146 Rev.006`. Pins were traced by continuity on
2026-04-18. The code uses [board.hpp](../common/board.hpp) and
[board.h](../common/board.h). If they disagree with this file, trust the code
and fix this file.

![PCB](images/pcb_top.jpg)

- MCU: STM32F072CB in LQFP48, 128 KB flash, 16 KB SRAM, no crystal (HSI48)
- Sensor: marked `1855 Rev 007`, on its own small board, see
  [SENSOR_1855.md](SENSOR_1855.md)
- Encoder: mechanical, about 24 detents per turn, 4 edges per detent, common pin to
  GND
- Switches: Omron for left and right, Kailh for the side buttons and wheel click

## Pins

| Pin | Name | What |
| --- | --- | --- |
| PA2 | Led1B | LED 1 blue |
| PA3 | Led2G | LED 2 green |
| PA4 | Led2B | LED 2 blue |
| PA6 | Led2R | LED 2 red |
| PA7 | Led3R | LED 3 red |
| PA8 | EncA | wheel encoder A |
| PA9 | EncB | wheel encoder B |
| PA11 | | USB D- |
| PA12 | | USB D+ |
| PA13 | | SWDIO, pad TP2 |
| PA14 | | SWCLK, pad TP3 |
| PA15 | SensorCs | sensor chip select, active low, plain GPIO |
| PB0 | Led3B | LED 3 blue |
| PB1 | Led3G | LED 3 green |
| PB3 | SensorSck | SPI1 SCK, AF0 |
| PB4 | SensorMiso | SPI1 MISO, AF0 |
| PB5 | SensorMosi | SPI1 MOSI, AF0 |
| PB6 | BtnMacro2 | side button, forward |
| PB7 | BtnMacro1 | side button, back |
| PB8 | Led1G | LED 1 green |
| PB9 | Led1R | LED 1 red |
| PB12 | BtnRmb | right button |
| PB13 | BtnScroll | wheel click |
| PB14 | BtnLmb | left button |
| PB15 | BtnDpi | DPI button, also enters DFU |

Buttons and encoder pins are active low and use internal pull-ups. LEDs have a
common anode on +5V and a low-side switch on each cathode, so HIGH means lit.
LEDs are numbered left to right.

Not used by the firmware: PA0, PA1, PA5, PA10, PB2, PB10, PB11.

## Memory

| Address | Size | What |
| --- | --- | --- |
| `0x08000000` | 16 KB | bootloader |
| `0x08004000` | 108 KB | firmware |
| `0x0801F000` | 4 KB | reserved for settings, two pages |
| `0x20003FFC` | 4 B | `BOOT_MAGIC` |

The firmware writes `0xB007F00D` to `BOOT_MAGIC` and resets to get into DFU. The
linker scripts keep this word out of RAM so nothing overwrites it. The
bootloader refuses to write below `0x08004000`, so a bad DFU upload cannot break it.
Updating the bootloader itself needs an ST-Link.

Cortex-M0 has no VTOR. The firmware copies its vector table to the start of SRAM
and maps SRAM to address 0.

## Sensor orientation

The sensor is rotated by 90 degrees.

![Axes](images/sensor_axes.svg)

The driver returns raw sensor axes, `main.cpp` converts them. If the cursor goes
sideways or backwards, look there first.

## First flash over SWD

> **Warning.** The stock mouse has RDP Level 1 and write protection on the first
> flash pages. Unlocking it erases the whole chip. If you do not have a dump of
> the stock firmware, you cannot go back. Making one without unlocking is
> possible, see [issue #1](https://github.com/TheB1t/g102-custom-fw/issues/1).

There is no SWD connector. Solder to the pads:

| Signal | Pad |
| --- | --- |
| SWDIO | TP2 |
| SWCLK | TP3 |
| NRST | TP4 |
| GND | any ground pad or the USB shield |

Before you start:

- Power the board from USB. Do **not** connect 3V3 from the ST-Link.
- Connect ST-Link GND to board GND, or SWD will not work or will read garbage.
- `BOOT0` is pulled low through `R20`. Pull it up to 3V3 through a 1-10 kOhm
  resistor and keep it high for the whole session. Without this you cannot halt
  the stock firmware, and if you release it midway SWD loses the chip.

Steps:

1. Connect the SWD wires, GND and BOOT0, then plug in USB.
2. Unlock. **This erases the flash:**

   ```bash
   openocd -f interface/stlink.cfg -c 'transport select hla_swd' \
           -f target/stm32f0x.cfg \
           -c 'init; reset halt; stm32f0x unlock 0; reset halt; exit'
   ```

3. Remove write protection. On some parts it stays even after the unlock:

   ```bash
   openocd -f interface/stlink.cfg -c 'transport select hla_swd' \
           -f target/stm32f0x.cfg \
           -c 'init; reset halt; flash protect 0 0 15 off; sleep 500; exit'
   ```

4. Build and flash the bootloader:

   ```bash
   pio run -e bootloader
   ./scripts/flash_bootloader.sh
   ```

5. Unplug USB, release BOOT0, disconnect SWD.
6. Plug USB in while holding DPI. If the LEDs fade one into another, the
   bootloader works. Flash the firmware over USB as described in the
   [README](../README.md#flash).
