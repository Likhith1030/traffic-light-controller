#include "mcu.h"
#include <cstring>

GPIO_TypeDef GPIOA = {};
GPIO_TypeDef GPIOB = {};
TIM_TypeDef  TIM0  = {};
NVIC_TypeDef NVIC  = {};

std::atomic<uint32_t> g_sys_ticks{0};

void (*ISR_Table[8])() = {};

void ISR_Register(IRQn irq, void (*handler)()) {
    ISR_Table[irq] = handler;
    NVIC.ISER |= (1u << irq);
}

void ISR_Trigger(IRQn irq) {
    if ((NVIC.ISER & (1u << irq)) && ISR_Table[irq])
        ISR_Table[irq]();
}
