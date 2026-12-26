/* Copyright (c) 2026 TheB1t
   SPDX-License-Identifier: MIT */

/* The last two flash pages hold settings, the 8 KB before them hold a plugin. The start of
   RAM holds a copy of the vector table, then the data of the plugin. The top of RAM is left
   out: 0x20003FFC holds the DFU request, see uDFU/include/udfu.h.
   scripts/build_plugin.py reads the regions plugin and plugin_ram from here. */
MEMORY
{
    rom         (rx)  : ORIGIN = 0x08004000, LENGTH = 100K
    plugin      (r)   : ORIGIN = 0x0801D000, LENGTH = 8K
    vectors_ram (rw)  : ORIGIN = 0x20000000, LENGTH = 256
    plugin_ram  (rw)  : ORIGIN = 0x20000100, LENGTH = 1K
    ram         (rwx) : ORIGIN = 0x20000500, LENGTH = 16K - 256 - 1K - 8
}

_plugin_slot       = ORIGIN(plugin);
_plugin_slot_size  = LENGTH(plugin);
_settings_page_a   = 0x0801F000;
_settings_page_b   = 0x0801F800;
_settings_page_sz  = 0x00000800;

SECTIONS {
    .vectors_sram (NOLOAD) : { KEEP(*(.vectors_sram)) } > vectors_ram
}

INCLUDE cortex-m-generic.ld
