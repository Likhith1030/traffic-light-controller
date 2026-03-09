#include "../hal/mcu.h"
#include "../hal/gpio.h"
#include "../bsp/board.h"
#include "traffic_fsm.h"

// ── TIM0 Update-Interrupt (1 Hz) ─────────────────────────────────────────────
void TIM0_UIF_IRQHandler() {
    g_sys_ticks.fetch_add(1, std::memory_order_relaxed);
    FSM_Tick();
}

// ── EXTI: Pedestrian button — North-South crossing ───────────────────────────
void EXTI_PedNS_IRQHandler() {
    // Only queue if NS green is active (or will be soon)
    g_req_ped_ns = true;
}

// ── EXTI: Pedestrian button — East-West crossing ─────────────────────────────
void EXTI_PedEW_IRQHandler() {
    g_req_ped_ew = true;
}

// ── EXTI: Emergency vehicle sensor ───────────────────────────────────────────
void EXTI_Emergency_IRQHandler() {
    g_req_emergency = true;
}
