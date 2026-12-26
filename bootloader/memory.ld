/* Copyright (c) 2026 TheB1t
   SPDX-License-Identifier: MIT */

/* Layout for uDFU. Keep in sync with firmware/link.ld and common/memory_map.h.
   The 4 KB after app are the settings. */
MEMORY
{
    boot (rx)  : ORIGIN = 0x08000000, LENGTH = 16K
    app  (rx)  : ORIGIN = 0x08004000, LENGTH = 108K
    ram  (rwx) : ORIGIN = 0x20000000, LENGTH = 16K
}

INCLUDE udfu.ld
