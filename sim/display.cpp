#include "display.h"
#include "../hal/mcu.h"
#include "../hal/gpio.h"
#include "../bsp/board.h"
#include "../firmware/traffic_fsm.h"
#include <cstdio>
#include <string>

// ── ANSI colour helpers ───────────────────────────────────────────────────────
#define CLR_RED     "\033[31m"
#define CLR_YELLOW  "\033[33m"
#define CLR_GREEN   "\033[32m"
#define CLR_CYAN    "\033[36m"
#define CLR_BOLD    "\033[1m"
#define CLR_RESET   "\033[0m"
#define CLR_DIM     "\033[2m"

static std::string led(const char* colour, const char* sym, bool on) {
    if (on)  return std::string(colour) + CLR_BOLD + sym + CLR_RESET;
    return   std::string(CLR_DIM)        + "○"     + CLR_RESET;
}

static std::string phase_name(Phase p) {
    switch (p) {
        case Phase::NS_GREEN:   return "NS GREEN";
        case Phase::NS_YELLOW:  return "NS YELLOW";
        case Phase::ALL_RED_1:
        case Phase::ALL_RED_2:  return "ALL RED";
        case Phase::EW_GREEN:   return "EW GREEN";
        case Phase::EW_YELLOW:  return "EW YELLOW";
        case Phase::EMERGENCY:  return "EMERGENCY";
        case Phase::NIGHT_FLASH:return "NIGHT FLASH";
        case Phase::PED_NS:     return "PEDESTRIAN NS";
        case Phase::PED_EW:     return "PEDESTRIAN EW";
    }
    return "?";
}

void Display_Clear() {
    printf("\033[H\033[J");
}

void Display_Render() {
    bool ns_r = GPIO_Read(&GPIOA, PIN_NS_RED);
    bool ns_y = GPIO_Read(&GPIOA, PIN_NS_YELLOW);
    bool ns_g = GPIO_Read(&GPIOA, PIN_NS_GREEN);

    bool ew_r = GPIO_Read(&GPIOA, PIN_EW_RED);
    bool ew_y = GPIO_Read(&GPIOA, PIN_EW_YELLOW);
    bool ew_g = GPIO_Read(&GPIOA, PIN_EW_GREEN);

    bool pns_walk  = GPIO_Read(&GPIOA, PIN_PED_NS_WALK);
    bool pns_dont  = GPIO_Read(&GPIOA, PIN_PED_NS_DONT_WALK);
    bool pew_walk  = GPIO_Read(&GPIOB, PIN_PED_EW_WALK);
    bool pew_dont  = GPIO_Read(&GPIOB, PIN_PED_EW_DONT_WALK);

    bool btn_pns   = GPIO_Read(&GPIOB, PIN_BTN_PED_NS);
    bool btn_pew   = GPIO_Read(&GPIOB, PIN_BTN_PED_EW);
    bool emg       = GPIO_Read(&GPIOB, PIN_SENSOR_EMERGENCY);
    bool night     = GPIO_Read(&GPIOB, PIN_SW_NIGHT_MODE);

    Display_Clear();

    printf(CLR_BOLD "════════════════════════════════════════════════════\n");
    printf("       Hardware Traffic Light Controller Sim\n");
    printf("════════════════════════════════════════════════════\n" CLR_RESET);
    printf("  Phase : " CLR_CYAN CLR_BOLD "%s" CLR_RESET
           "   Tick: %u   Emergency:%s  Night:%s\n\n",
           phase_name(FSM_GetPhase()).c_str(),
           g_sys_ticks.load(),
           emg ? CLR_RED "YES" CLR_RESET : "no",
           night ? CLR_YELLOW "YES" CLR_RESET : "no");

    //           North
    printf("                   ║\n");
    printf("              %s  %s  %s     ← North-South lights\n",
           led(CLR_RED, "●", ns_r).c_str(),
           led(CLR_YELLOW, "●", ns_y).c_str(),
           led(CLR_GREEN, "●", ns_g).c_str());
    printf("   Ped NS: %s/%s\n",
           led(CLR_GREEN, "♟", pns_walk).c_str(),
           led(CLR_RED,   "♟", pns_dont).c_str());
    printf("       ════════════╬════════════\n");
    // EW row
    printf("  %s  %s  %s    ╬    %s  %s  %s\n",
           led(CLR_RED,    "●", ew_r).c_str(),
           led(CLR_YELLOW, "●", ew_y).c_str(),
           led(CLR_GREEN,  "●", ew_g).c_str(),
           led(CLR_GREEN,  "●", ew_g).c_str(),
           led(CLR_YELLOW, "●", ew_y).c_str(),
           led(CLR_RED,    "●", ew_r).c_str());
    printf("  ← West               East →\n");
    printf("   Ped EW: %s/%s\n",
           led(CLR_GREEN, "♟", pew_walk).c_str(),
           led(CLR_RED,   "♟", pew_dont).c_str());
    printf("       ════════════╬════════════\n");
    printf("              %s  %s  %s     ← South-North lights\n",
           led(CLR_RED, "●", ns_r).c_str(),
           led(CLR_YELLOW, "●", ns_y).c_str(),
           led(CLR_GREEN, "●", ns_g).c_str());
    printf("                   ║\n");
    printf("                 South\n\n");

    // ── Register dump ─────────────────────────────────────────────────────────
    printf("── Hardware Registers ───────────────────────────────\n");
    printf("  GPIOA.ODR = 0x%02X   GPIOA.MODER = 0x%02X\n",
           GPIOA.ODR, GPIOA.MODER);
    printf("  GPIOB.ODR = 0x%02X   GPIOB.IDR   = 0x%02X\n",
           GPIOB.ODR, GPIOB.IDR);
    printf("  TIM0.CNT  = %-5u  TIM0.SR  = 0x%02X\n",
           TIM0.CNT, TIM0.SR);
    printf("  NVIC.ISER = 0x%08X\n", NVIC.ISER);

    // ── Input states ─────────────────────────────────────────────────────────
    printf("── Input Lines (IDR) ────────────────────────────────\n");
    printf("  PB2 BTN_PED_NS=%d  PB3 BTN_PED_EW=%d  "
           "PB4 EMRG=%d  PB5 NIGHT=%d\n\n",
           btn_pns, btn_pew, emg, night);

    printf("── Controls ─────────────────────────────────────────\n");
    printf("  [p] Ped NS  [q] Ped EW  [e] Emergency  "
           "[n] Night toggle  [s] Step  [r] Run  [x] Exit\n");
}
