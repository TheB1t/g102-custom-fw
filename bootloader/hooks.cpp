// Copyright (c) 2026 TheB1t
// SPDX-License-Identifier: MIT

// uDFU hooks for the mouse, see uDFU/include/udfu_hooks.h.
// DPI held at power on opens DFU, a click of the forward button leaves it.

#include <libopencm3/cm3/systick.h>

#include "common/board.hpp"
#include "udfu_hooks.h"

using board::G102;

static volatile uint32_t ms = 0;

extern "C" void sys_tick_handler() {
    ms++;
}

bool udfu_enter() {
    rcc_periph_clock_enable(RCC_GPIOB);
    G102::BtnDpi::setup_input_pullup();
    for (volatile int i = 0; i < 10000; i++) { }    // let the pull settle
    bool pressed = !G102::BtnDpi::read();

    // Restore the reset state of the port.
    rcc_periph_reset_pulse(RST_GPIOB);
    rcc_periph_clock_disable(RCC_GPIOB);

    return pressed;
}

void udfu_init() {
    rcc_periph_clock_enable(RCC_GPIOA);
    rcc_periph_clock_enable(RCC_GPIOB);

    G102::BtnMacro2::setup_input_pullup();
    G102::Led1R::setup_output_pp();
    G102::Led2R::setup_output_pp();
    G102::Led3R::setup_output_pp();
    G102::Led1B::setup_output_pp();
    G102::Led2B::setup_output_pp();
    G102::Led3B::setup_output_pp();

    systick_set_clocksource(STK_CSR_CLKSOURCE_AHB);
    systick_set_reload(48000 - 1);      // 1 ms
    systick_interrupt_enable();
    systick_counter_enable();
}

// Waiting: red breathes. Download: blue runs. Error: red blinks. SysTick gives the PWM,
// the LEDs get 25% at most.
static void show(udfu_state state, uint32_t now) {
    uint32_t phase = systick_get_value();
    uint32_t wave  = now & 1024 ? 1023 - (now & 1023) : now & 1023;
    uint32_t step  = now >> 7 & 3;

    bool dim  = phase < 12000;
    bool red  = state == UDFU_IDLE ? phase < wave * 12 : state == UDFU_ERROR && dim && now & 256;
    bool blue = state == UDFU_BUSY && dim;

    G102::Led1R::write(red);
    G102::Led2R::write(red);
    G102::Led3R::write(red);
    G102::Led1B::write(blue && step == 0);
    G102::Led2B::write(blue && step == 1);
    G102::Led3B::write(blue && step == 2);
}

// True when the button is released after a press.
static bool forward_clicked(uint32_t now) {
    static uint32_t last_ms = 0;
    static bool     pressed = false;

    if (now - last_ms < 20)     // debounce
        return false;
    last_ms = now;

    bool before = pressed;
    pressed = !G102::BtnMacro2::read();
    return before && !pressed;
}

bool udfu_loop(udfu_state state) {
    uint32_t now = ms;

    show(state, now);
    return forward_clicked(now);
}
