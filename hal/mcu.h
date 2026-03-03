#pragma once
/*
 * Simulated MCU — memory-mapped peripheral registers.
 * Mirrors the register layout of a Cortex-M class device.
 *
 *  PORT A  (output) — traffic & pedestrian LEDs
 *  PORT B  (mixed)  — pedestrian LEDs (out) + sensor inputs
 *  TIMER 0          — 1-second base tick via compare-match ISR
 *  NVIC             — interrupt enable / pending flags
 */

#include <cstdint>
#include <atomic>

// ── GPIO register block ───────────────────────────────────────────────────────
struct GPIO_TypeDef {
    uint8_t MODER;   // 0 = input, 1 = output  (bit per pin)
    uint8_t ODR;     // Output Data Register
    uint8_t IDR;     // Input  Data Register   (driven by simulator)
    uint8_t PUPDR;   // Pull-up enable mask
};

// ── Timer register block ─────────────────────────────────────────────────────
struct TIM_TypeDef {
    uint16_t PSC;    // Prescaler
    uint16_t ARR;    // Auto-Reload (period)
    uint16_t CNT;    // Counter
    uint8_t  CR1;    // Control  (bit 0 = CEN enable)
    uint8_t  DIER;   // DMA/Interrupt Enable (bit 0 = UIE — update-interrupt)
    uint8_t  SR;     // Status   (bit 0 = UIF — update-interrupt flag)
};

// ── Interrupt controller (NVIC) ──────────────────────────────────────────────
struct NVIC_TypeDef {
    uint32_t ISER;   // Interrupt Set-Enable Register
    uint32_t ICPR;   // Interrupt Clear-Pending Register
    uint32_t IPR[4]; // Priority registers (unused in sim, kept for realism)
};

// ── Interrupt vector numbers ──────────────────────────────────────────────────
enum IRQn : uint8_t {
    TIM0_IRQn    = 0,
    EXTI_PB2_IRQn = 1,   // Pedestrian button NS
    EXTI_PB3_IRQn = 2,   // Pedestrian button EW
    EXTI_PB4_IRQn = 3,   // Emergency sensor
};

// ── Peripheral instances (global, like a real MCU's memory map) ───────────────
extern GPIO_TypeDef  GPIOA;
extern GPIO_TypeDef  GPIOB;
extern TIM_TypeDef   TIM0;
extern NVIC_TypeDef  NVIC;

// ── ISR function-pointer table (set by firmware) ─────────────────────────────
extern void (*ISR_Table[8])();

void ISR_Register(IRQn irq, void (*handler)());
void ISR_Trigger (IRQn irq);         // called by simulator engine

// ── Atomic tick counter incremented by TIM0 ISR ─────────────────────────────
extern std::atomic<uint32_t> g_sys_ticks;
