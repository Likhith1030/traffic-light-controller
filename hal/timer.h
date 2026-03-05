#pragma once
#include "mcu.h"

/*
 * TIM0 — 1-second base-tick timer.
 *
 * Real hardware: system clock / PSC counts up to ARR, then fires UIE interrupt.
 * Simulation:    sim engine calls TIM0_Tick() once per simulated second.
 */

void TIM0_Init();   // configure registers, register ISR
void TIM0_Tick();   // advance counter; fires ISR when ARR reached (sim engine calls this)
