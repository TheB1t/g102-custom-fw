/* Copyright (c) 2026 TheB1t
   SPDX-License-Identifier: MIT */

/* The last two flash pages hold settings. The start of RAM holds a copy of the vector
   table. The top of RAM is left out: 0x20003FFC holds the DFU request for the bootloader. */
MEMORY
{
    rom         (rx)  : ORIGIN = 0x08004000, LENGTH = 108K
    vectors_ram (rw)  : ORIGIN = 0x20000000, LENGTH = 256
    ram         (rwx) : ORIGIN = 0x20000100, LENGTH = 16K - 256 - 8
}

_boot_magic_addr   = 0x20003FFC;
_settings_page_a   = 0x0801F000;
_settings_page_b   = 0x0801F800;
_settings_page_sz  = 0x00000800;

SECTIONS {
    .vectors_sram (NOLOAD) : { KEEP(*(.vectors_sram)) } > vectors_ram
}

INCLUDE cortex-m-generic.ld
