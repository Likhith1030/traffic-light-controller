#pragma once
/*
 * Board Support Package — physical pin assignments.
 *
 *  PORT A  (all outputs)
 *  ┌────────────────────────────────────────┐
 *  │ Bit │ Signal           │ Component     │
 *  ├─────┼──────────────────┼───────────────┤
 *  │  0  │ NS_RED           │ LED (red)     │
 *  │  1  │ NS_YELLOW        │ LED (yellow)  │
 *  │  2  │ NS_GREEN         │ LED (green)   │
 *  │  3  │ EW_RED           │ LED (red)     │
 *  │  4  │ EW_YELLOW        │ LED (yellow)  │
 *  │  5  │ EW_GREEN         │ LED (green)   │
 *  │  6  │ PED_NS_WALK      │ LED (green ♟)│
 *  │  7  │ PED_NS_DONT_WALK │ LED (red ♟)  │
 *  └─────┴──────────────────┴───────────────┘
 *
 *  PORT B  (bits 0–1 output; bits 2–5 input)
 *  ┌────────────────────────────────────────┐
 *  │ Bit │ Signal           │ Component     │
 *  ├─────┼──────────────────┼───────────────┤
 *  │  0  │ PED_EW_WALK      │ LED (green ♟)│
 *  │  1  │ PED_EW_DONT_WALK │ LED (red ♟)  │
 *  │  2  │ BTN_PED_NS       │ Push button   │
 *  │  3  │ BTN_PED_EW       │ Push button   │
 *  │  4  │ SENSOR_EMERGENCY │ IR/RF sensor  │
 *  │  5  │ SW_NIGHT_MODE    │ Toggle switch │
 *  └─────┴──────────────────┴───────────────┘
 */

#include "../hal/mcu.h"

// ── Port A pin numbers ────────────────────────────────────────────────────────
#define PIN_NS_RED            0
#define PIN_NS_YELLOW         1
#define PIN_NS_GREEN          2
#define PIN_EW_RED            3
#define PIN_EW_YELLOW         4
#define PIN_EW_GREEN          5
#define PIN_PED_NS_WALK       6
#define PIN_PED_NS_DONT_WALK  7

// ── Port B pin numbers ────────────────────────────────────────────────────────
#define PIN_PED_EW_WALK       0
#define PIN_PED_EW_DONT_WALK  1
#define PIN_BTN_PED_NS        2
#define PIN_BTN_PED_EW        3
#define PIN_SENSOR_EMERGENCY  4
#define PIN_SW_NIGHT_MODE     5

void BSP_Init();  // configure all pins, timer
