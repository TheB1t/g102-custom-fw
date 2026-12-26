#!/usr/bin/env bash
# Copyright (c) 2026 TheB1t
# SPDX-License-Identifier: MIT

# Build a plugin and send it to the mouse:
#   ./scripts/flash_plugin.sh plugins/scroll.c
set -euo pipefail

DIR="$(dirname "$0")"
BIN="$DIR/../.pio/plugin.bin"
"$DIR/build_plugin.py" "$1" -o "$BIN"
read -rp "Hold DPI, press back and forward. When the LEDs blink, press Enter. "
dfu-util -d 046d:c092 -D "$BIN"
