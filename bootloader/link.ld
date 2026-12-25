/* Copyright (c) 2026 TheB1t
   SPDX-License-Identifier: MIT */

/* The first 16 KB of flash. The top of RAM is left out: 0x20003FFC holds the DFU request
   from the firmware and the stack must not overwrite it. */
MEMORY
{
    rom  (rx)  : ORIGIN = 0x08000000, LENGTH = 16K
    ram  (rwx) : ORIGIN = 0x20000000, LENGTH = 16K - 8
}

_boot_magic_addr = 0x20003FFC;

INCLUDE cortex-m-generic.ld
