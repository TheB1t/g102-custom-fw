#!/usr/bin/env bash
# Copyright (c) 2026 TheB1t
# SPDX-License-Identifier: MIT

# Flash the bootloader over ST-Link. Needed once, later updates go over USB.
set -euo pipefail

ELF="$(dirname "$0")/../.pio/build/bootloader/firmware.elf"
[ -f "$ELF" ] || { echo "Build bootloader first: pio run -e bootloader"; exit 1; }

openocd -f interface/stlink.cfg -c "transport select hla_swd" \
        -f target/stm32f0x.cfg \
        -c "program $ELF verify reset exit"
