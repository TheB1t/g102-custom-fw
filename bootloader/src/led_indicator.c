// Copyright (c) 2026 TheB1t
// SPDX-License-Identifier: MIT

// DFU mode indicator: the red channels of the three LEDs fade one into another.

#include <stdint.h>
#include <libopencm3/cm3/systick.h>
#include <libopencm3/stm32/rcc.h>
#include <libopencm3/stm32/gpio.h>
#include "board.h"
#include "led_indicator.h"

static volatile uint32_t tick_ms = 0;

void sys_tick_handler(void) {
    tick_ms++;
}

// SysTick runs at 1 kHz. Its counter is also the PWM phase, so no other timer is
// needed.
#define SYSTICK_RELOAD  48000u
#define MAX_DUTY        (SYSTICK_RELOAD / 4u)
#define FADE_MS         800u

static const uint32_t led_ports[3] = {LED1_PORT, LED2_PORT, LED3_PORT};
static const uint16_t led_pins[3]  = {LED1_PIN,  LED2_PIN,  LED3_PIN};

void led_indicator_init(void) {
    rcc_periph_clock_enable(RCC_GPIOA);
    rcc_periph_clock_enable(RCC_GPIOB);
    for (int i = 0; i < 3; i++) {
        gpio_mode_setup(led_ports[i], GPIO_MODE_OUTPUT, GPIO_PUPD_NONE, led_pins[i]);
        gpio_set_output_options(led_ports[i], GPIO_OTYPE_PP,
                                GPIO_OSPEED_LOW, led_pins[i]);
        gpio_clear(led_ports[i], led_pins[i]);
    }

    systick_set_clocksource(STK_CSR_CLKSOURCE_AHB);
    systick_set_reload(SYSTICK_RELOAD - 1);
    systick_clear();
    systick_interrupt_enable();
    systick_counter_enable();
}

void led_indicator_tick(void) {
    uint32_t now      = tick_ms;
    uint32_t fade_pos = now % FADE_MS;
    uint8_t  outgoing = (now / FADE_MS) % 3u;
    uint8_t  incoming = (outgoing + 1u) % 3u;

    uint32_t duty_in  = (MAX_DUTY * fade_pos) / FADE_MS;
    uint32_t duty_out = MAX_DUTY - duty_in;

    // SysTick counts down.
    uint32_t phase = (SYSTICK_RELOAD - 1u) - systick_get_value();

    for (int i = 0; i < 3; i++) {
        uint32_t duty = (i == outgoing) ? duty_out
                      : (i == incoming) ? duty_in
                      : 0u;
        if (phase < duty) gpio_set(led_ports[i], led_pins[i]);
        else              gpio_clear(led_ports[i], led_pins[i]);
    }
}
