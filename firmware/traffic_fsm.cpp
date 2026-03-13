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
            if (GPIO_Read(&GPIOB, PIN_SENSOR_EMERGENCY)) {
                set_ns(false, false, true);
                set_ew(true,  false, false);
            } else {
                set_ns(true,  false, false);
                set_ew(false, false, true);
            }
            set_ped_ns(false); set_ped_ew(false);
            s_duration = 255;
            break;

        case Phase::NIGHT_FLASH:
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

Phase FSM_GetPhase() { return s_phase; }
