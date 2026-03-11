#pragma once
#include <cstdint>

/*
 * Traffic Light FSM — runs entirely through hardware register reads/writes.
 * No abstraction layer above GPIO; firmware manipulates ODR/IDR directly.
 */

enum class Phase : uint8_t {
    NS_GREEN   = 0,
    NS_YELLOW  = 1,
    ALL_RED_1  = 2,
    EW_GREEN   = 3,
    EW_YELLOW  = 4,
    ALL_RED_2  = 5,
    EMERGENCY  = 6,
    NIGHT_FLASH= 7,
    PED_NS     = 8,   // extended NS green for pedestrians crossing NS
    PED_EW     = 9,
};

// Timing configuration (seconds) — could be stored in flash in real hardware
struct TimingConfig {
    uint8_t green_ns   = 15;
    uint8_t green_ew   = 15;
    uint8_t yellow     = 4;
    uint8_t all_red    = 2;
    uint8_t ped_walk   = 10;  // pedestrian walk interval
};

extern TimingConfig g_timing;

// Called once at startup
void FSM_Init();

// Called on every 1-second timer tick (from ISR)
void FSM_Tick();

// Request flags set by ISR handlers, consumed by FSM_Tick
extern volatile bool g_req_ped_ns;
extern volatile bool g_req_ped_ew;
extern volatile bool g_req_emergency;
extern volatile bool g_emergency_active;

Phase FSM_GetPhase();
