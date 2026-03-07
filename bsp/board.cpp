#include "board.h"
#include "../hal/gpio.h"
#include "../hal/timer.h"
#include "../hal/mcu.h"

// Forward declarations — EXTI ISRs in firmware/isr.cpp
extern void EXTI_PedNS_IRQHandler();
extern void EXTI_PedEW_IRQHandler();
extern void EXTI_Emergency_IRQHandler();

void BSP_Init() {
    // ── Port A — all outputs ─────────────────────────────────────────────────
    for (int pin = 0; pin <= 7; ++pin)
        GPIO_SetOutput(&GPIOA, pin);

    // All lights off initially
    GPIOA.ODR = 0x00;

    // ── Port B — bits 0–1 output, bits 2–5 input ────────────────────────────
    GPIO_SetOutput(&GPIOB, PIN_PED_EW_WALK);
    GPIO_SetOutput(&GPIOB, PIN_PED_EW_DONT_WALK);
    GPIO_SetInput (&GPIOB, PIN_BTN_PED_NS);
    GPIO_SetInput (&GPIOB, PIN_BTN_PED_EW);
    GPIO_SetInput (&GPIOB, PIN_SENSOR_EMERGENCY);
    GPIO_SetInput (&GPIOB, PIN_SW_NIGHT_MODE);

    // Pedestrian LEDs off
    GPIO_Clear(&GPIOB, PIN_PED_EW_WALK);
    GPIO_Clear(&GPIOB, PIN_PED_EW_DONT_WALK);

    // ── Register EXTI-style ISRs for inputs ──────────────────────────────────
    ISR_Register(EXTI_PB2_IRQn, EXTI_PedNS_IRQHandler);
    ISR_Register(EXTI_PB3_IRQn, EXTI_PedEW_IRQHandler);
    ISR_Register(EXTI_PB4_IRQn, EXTI_Emergency_IRQHandler);

    // ── Timer ────────────────────────────────────────────────────────────────
    TIM0_Init();
}
