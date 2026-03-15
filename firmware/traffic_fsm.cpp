#include "traffic_fsm.h"
#include "../hal/gpio.h"
#include "../hal/mcu.h"
#include "../bsp/board.h"

TimingConfig g_timing;

volatile bool g_req_ped_ns      = false;
volatile bool g_req_ped_ew      = false;
volatile bool g_req_emergency   = false;
volatile bool g_emergency_active= false;

static Phase   s_phase    = Phase::NS_GREEN;
static uint8_t s_elapsed  = 0;
static uint8_t s_duration = 0;
static bool    s_night_flash_state = false;

// ── Low-level light helpers (direct register writes) ─────────────────────────

static void lights_all_off() {
    GPIOA.ODR = 0x00;
    GPIO_Clear(&GPIOB, PIN_PED_EW_WALK);
    GPIO_Clear(&GPIOB, PIN_PED_EW_DONT_WALK);
}

static void set_ns(bool red, bool yellow, bool green) {
    if (red)    GPIO_Set(&GPIOA, PIN_NS_RED);    else GPIO_Clear(&GPIOA, PIN_NS_RED);
    if (yellow) GPIO_Set(&GPIOA, PIN_NS_YELLOW); else GPIO_Clear(&GPIOA, PIN_NS_YELLOW);
    if (green)  GPIO_Set(&GPIOA, PIN_NS_GREEN);  else GPIO_Clear(&GPIOA, PIN_NS_GREEN);
}

static void set_ew(bool red, bool yellow, bool green) {
    if (red)    GPIO_Set(&GPIOA, PIN_EW_RED);    else GPIO_Clear(&GPIOA, PIN_EW_RED);
    if (yellow) GPIO_Set(&GPIOA, PIN_EW_YELLOW); else GPIO_Clear(&GPIOA, PIN_EW_YELLOW);
    if (green)  GPIO_Set(&GPIOA, PIN_EW_GREEN);  else GPIO_Clear(&GPIOA, PIN_EW_GREEN);
}

static void set_ped_ns(bool walk) {
    if (walk) {
        GPIO_Set  (&GPIOA, PIN_PED_NS_WALK);
        GPIO_Clear(&GPIOA, PIN_PED_NS_DONT_WALK);
    } else {
        GPIO_Clear(&GPIOA, PIN_PED_NS_WALK);
        GPIO_Set  (&GPIOA, PIN_PED_NS_DONT_WALK);
    }
}

static void set_ped_ew(bool walk) {
    if (walk) {
        GPIO_Set  (&GPIOB, PIN_PED_EW_WALK);
        GPIO_Clear(&GPIOB, PIN_PED_EW_DONT_WALK);
    } else {
        GPIO_Clear(&GPIOB, PIN_PED_EW_WALK);
        GPIO_Set  (&GPIOB, PIN_PED_EW_DONT_WALK);
    }
}

// ── Phase entry logic ─────────────────────────────────────────────────────────

static void enter_phase(Phase p) {
    s_phase   = p;
    s_elapsed = 0;

    switch (p) {
        case Phase::NS_GREEN:
            set_ns(false, false, true);
            set_ew(true,  false, false);
            set_ped_ns(false); set_ped_ew(false);
            s_duration = g_timing.green_ns;
            break;

        case Phase::NS_YELLOW:
            set_ns(false, true, false);
            set_ew(true,  false, false);
            set_ped_ns(false); set_ped_ew(false);
            s_duration = g_timing.yellow;
            break;

        case Phase::ALL_RED_1:
        case Phase::ALL_RED_2:
            set_ns(true, false, false);
            set_ew(true, false, false);
            set_ped_ns(false); set_ped_ew(false);
            s_duration = g_timing.all_red;
            break;

        case Phase::EW_GREEN:
            set_ns(true,  false, false);
            set_ew(false, false, true);
            set_ped_ns(false); set_ped_ew(false);
            s_duration = g_timing.green_ew;
            break;

        case Phase::EW_YELLOW:
            set_ns(true,  false, false);
            set_ew(false, true, false);
            set_ped_ns(false); set_ped_ew(false);
            s_duration = g_timing.yellow;
            break;

        case Phase::PED_NS:
            // NS stays green, pedestrians may cross NS direction
            set_ns(false, false, true);
            set_ew(true,  false, false);
            set_ped_ns(true); set_ped_ew(false);
            s_duration = g_timing.ped_walk;
            break;

        case Phase::PED_EW:
            set_ns(true,  false, false);
            set_ew(false, false, true);
            set_ped_ns(false); set_ped_ew(true);
            s_duration = g_timing.ped_walk;
            break;

        case Phase::EMERGENCY:
            // Emergency direction driven by IDR sensor bit
            // If NS sensor active → NS green; else EW green
            if (GPIO_Read(&GPIOB, PIN_SENSOR_EMERGENCY)) {
                set_ns(false, false, true);
                set_ew(true,  false, false);
            } else {
                set_ns(true,  false, false);
                set_ew(false, false, true);
            }
            set_ped_ns(false); set_ped_ew(false);
            s_duration = 255;  // hold until cleared
            break;

        case Phase::NIGHT_FLASH:
            // Handled in tick (flashing), just init state
            s_night_flash_state = false;
            s_duration = 255;
            break;
    }
}

// ── Normal cycle transition table ─────────────────────────────────────────────

static Phase next_normal_phase(Phase p) {
    switch (p) {
        case Phase::NS_GREEN:  return Phase::NS_YELLOW;
        case Phase::NS_YELLOW: return Phase::ALL_RED_1;
        case Phase::ALL_RED_1: return Phase::EW_GREEN;
        case Phase::EW_GREEN:  return Phase::EW_YELLOW;
        case Phase::EW_YELLOW: return Phase::ALL_RED_2;
        case Phase::ALL_RED_2: return Phase::NS_GREEN;
        default:               return Phase::NS_GREEN;
    }
}

// ── FSM init ─────────────────────────────────────────────────────────────────

void FSM_Init() {
    lights_all_off();
    enter_phase(Phase::NS_GREEN);
}

// ── FSM tick (called every 1s from TIM0 ISR) ─────────────────────────────────

void FSM_Tick() {
    // Night mode check (hardware switch on PB5)
    bool night = GPIO_Read(&GPIOB, PIN_SW_NIGHT_MODE);
    if (night && s_phase != Phase::NIGHT_FLASH) {
        enter_phase(Phase::NIGHT_FLASH);
        return;
    }

    // Emergency overrides everything
    if (g_req_emergency) {
        g_req_emergency  = false;
        g_emergency_active = true;
        enter_phase(Phase::EMERGENCY);
        return;
    }
    if (g_emergency_active) {
        // Stay in emergency until sensor de-asserts
        if (!GPIO_Read(&GPIOB, PIN_SENSOR_EMERGENCY)) {
            g_emergency_active = false;
            enter_phase(Phase::NS_GREEN);
        }
        return;
    }

    if (s_phase == Phase::NIGHT_FLASH) {
        if (!night) { enter_phase(Phase::NS_GREEN); return; }
        // Toggle both lights every tick
        s_night_flash_state = !s_night_flash_state;
        if (s_night_flash_state) {
            set_ns(false, true, false);   // yellow on
            set_ew(false, true, false);
        } else {
            set_ns(false, false, false);  // all off
            set_ew(false, false, false);
        }
        return;
    }

    s_elapsed++;

    // Pedestrian requests: honour at end of current NS or EW green
    if (s_elapsed >= s_duration) {
        if (s_phase == Phase::NS_GREEN && g_req_ped_ns) {
            g_req_ped_ns = false;
            enter_phase(Phase::PED_NS);
        } else if (s_phase == Phase::EW_GREEN && g_req_ped_ew) {
            g_req_ped_ew = false;
            enter_phase(Phase::PED_EW);
        } else if (s_phase == Phase::PED_NS || s_phase == Phase::PED_EW) {
            // After pedestrian walk, go to yellow then cycle continues
            if (s_phase == Phase::PED_NS) {
                enter_phase(Phase::NS_YELLOW);
            } else {
                enter_phase(Phase::EW_YELLOW);
            }
        } else {
            enter_phase(next_normal_phase(s_phase));
        }
    }
}

Phase FSM_GetPhase() { return s_phase; }
