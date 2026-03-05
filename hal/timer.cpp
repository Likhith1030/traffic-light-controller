#include "timer.h"

// Forward declaration — ISR implemented in firmware/isr.cpp
extern void TIM0_UIF_IRQHandler();

void TIM0_Init() {
    TIM0.PSC  = 0;      // no prescaler in simulation
    TIM0.ARR  = 1;      // fire every 1 count (= 1 simulated second)
    TIM0.CNT  = 0;
    TIM0.CR1  = 0x01;   // CEN — counter enable
    TIM0.DIER = 0x01;   // UIE — update interrupt enable

    ISR_Register(TIM0_IRQn, TIM0_UIF_IRQHandler);
}

void TIM0_Tick() {
    if (!(TIM0.CR1 & 0x01)) return;  // timer not enabled

    TIM0.CNT++;
    if (TIM0.CNT >= TIM0.ARR) {
        TIM0.CNT = 0;
        TIM0.SR |= 0x01;              // set UIF flag
        if (TIM0.DIER & 0x01)
            ISR_Trigger(TIM0_IRQn);
        TIM0.SR &= ~0x01;             // clear UIF after ISR returns
    }
}
