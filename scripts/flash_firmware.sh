#!/usr/bin/env bash
# Copyright (c) 2026 TheB1t
# SPDX-License-Identifier: MIT

# Build the firmware and upload it over USB. The mouse must be in DFU mode.
set -euo pipefail

BIN="$(dirname "$0")/../.pio/build/firmware/firmware.bin"
pio run -e firmware
dfu-util -d 0483:df11 -a 0 -D "$BIN"
