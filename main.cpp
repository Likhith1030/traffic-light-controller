#include "bsp/board.h"
#include "firmware/traffic_fsm.h"
#include "hal/timer.h"
#include "hal/gpio.h"
#include "hal/mcu.h"
#include "sim/display.h"
#include <cstdio>
#include <cstring>
#include <thread>
#include <chrono>
#include <termios.h>
#include <unistd.h>

// ── Terminal raw-mode helpers (non-blocking key read) ─────────────────────────
static termios g_orig_termios;

static void term_raw() {
    tcgetattr(STDIN_FILENO, &g_orig_termios);
    termios raw = g_orig_termios;
    raw.c_lflag &= ~(ICANON | ECHO);
    raw.c_cc[VMIN]  = 0;
    raw.c_cc[VTIME] = 0;
    tcsetattr(STDIN_FILENO, TCSANOW, &raw);
}

static void term_restore() {
    tcsetattr(STDIN_FILENO, TCSANOW, &g_orig_termios);
}

static int key_poll() {
    char c = 0;
    return (read(STDIN_FILENO, &c, 1) == 1) ? (int)(unsigned char)c : -1;
}

// ── Simulate a button press (rising edge → EXTI ISR) ─────────────────────────
static void inject_button(IRQn irq, GPIO_TypeDef* port, uint8_t pin) {
    GPIO_Inject(port, pin, true);
    ISR_Trigger(irq);
    GPIO_Inject(port, pin, false);  // self-clear (momentary)
}

// ── Entry point ───────────────────────────────────────────────────────────────
int main() {
    // Hardware init (identical to what firmware_main() would call on real MCU)
    BSP_Init();
    FSM_Init();

    term_raw();
    atexit(term_restore);

    bool running = true;
    bool auto_run = false;

    while (running) {
        Display_Render();

        if (auto_run) {
            std::this_thread::sleep_for(std::chrono::milliseconds(50));
            int k = key_poll();
            if (k != -1) {
                // Any key stops auto-run; process it below
                auto_run = false;
                // fall through with 'k'
                switch (k) {
                    case 'x': case 'X': running = false; break;
                    default: break;
                }
            } else {
                // Advance one simulated second
                static auto last = std::chrono::steady_clock::now();
                auto now = std::chrono::steady_clock::now();
                if (now - last >= std::chrono::seconds(1)) {
                    last = now;
                    TIM0_Tick();
                }
            }
            continue;
        }

        // Wait for a keypress
        int k = -1;
        while (k == -1) {
            std::this_thread::sleep_for(std::chrono::milliseconds(30));
            k = key_poll();
        }

        switch (k) {
            case 'p': case 'P':
                // Pedestrian NS button press
                inject_button(EXTI_PB2_IRQn, &GPIOB, PIN_BTN_PED_NS);
                break;

            case 'q': case 'Q':
                // Pedestrian EW button press
                inject_button(EXTI_PB3_IRQn, &GPIOB, PIN_BTN_PED_EW);
                break;

            case 'e': case 'E':
                // Emergency sensor toggle
                if (GPIO_Read(&GPIOB, PIN_SENSOR_EMERGENCY)) {
                    GPIO_Inject(&GPIOB, PIN_SENSOR_EMERGENCY, false);
                    // De-assert: FSM will detect in next tick
                } else {
                    GPIO_Inject(&GPIOB, PIN_SENSOR_EMERGENCY, true);
                    ISR_Trigger(EXTI_PB4_IRQn);
                }
                break;

            case 'n': case 'N':
                // Night mode switch toggle (PB5)
                GPIO_Inject(&GPIOB, PIN_SW_NIGHT_MODE,
                            !GPIO_Read(&GPIOB, PIN_SW_NIGHT_MODE));
                break;

            case 's': case 'S':
                // Single tick (like manually clocking the MCU)
                TIM0_Tick();
                break;

            case 'r': case 'R':
                // Real-time auto-run
                auto_run = true;
                break;

            case 'x': case 'X':
                running = false;
                break;

            default:
                break;
        }
    }

    Display_Clear();
    printf("Simulation ended. Sys ticks: %u\n", g_sys_ticks.load());
    printf("Final GPIOA.ODR = 0x%02X  GPIOB.ODR = 0x%02X\n",
           GPIOA.ODR, GPIOB.ODR);
    return 0;
}
