// Copyright (c) 2026 TheB1t
// SPDX-License-Identifier: MIT

// Functions of the mouse for plugins, see README.md. The firmware, the plugins and
// scripts/build_plugin.py take the list from here. Add new functions at the end: plugins
// call them by number.
#pragma once

#include <stdint.h>

#define MOUSE_API(F) \
    F(uint32_t, buttons,     (void)) \
    F(int32_t,  dx,          (void)) \
    F(int32_t,  dy,          (void)) \
    F(int32_t,  wheel,       (void)) \
    F(void,     set_buttons, (uint32_t buttons)) \
    F(void,     set_motion,  (int32_t dx, int32_t dy)) \
    F(void,     set_wheel,   (int32_t ticks)) \
    F(uint32_t, ms,          (void)) \
    F(void,     set_led,     (uint32_t led, uint32_t rgb)) \
    F(void,     set_dpi,     (uint32_t code))

enum {
    LEFT    = 1,
    RIGHT   = 2,
    MIDDLE  = 4,
    BACK    = 8,
    FORWARD = 16,
};

#ifdef __wasm__
#define IMPORT(ret, name, args) \
    __attribute__((import_module("mouse"), import_name(#name))) ret name args;
MOUSE_API(IMPORT)

// Defined by the plugin. Runs once per millisecond.
__attribute__((export_name("tick"))) void tick(void);
#endif
