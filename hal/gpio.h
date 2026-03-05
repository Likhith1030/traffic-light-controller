#pragma once
#include "mcu.h"

// Pin direction
inline void GPIO_SetOutput(GPIO_TypeDef* port, uint8_t pin) {
    port->MODER |= (1u << pin);
}
inline void GPIO_SetInput(GPIO_TypeDef* port, uint8_t pin) {
    port->MODER &= ~(1u << pin);
    port->PUPDR |=  (1u << pin); // enable pull-down on inputs
}

// Write output
inline void GPIO_Set  (GPIO_TypeDef* port, uint8_t pin) { port->ODR |=  (1u << pin); }
inline void GPIO_Clear(GPIO_TypeDef* port, uint8_t pin) { port->ODR &= ~(1u << pin); }
inline void GPIO_Toggle(GPIO_TypeDef* port, uint8_t pin){ port->ODR ^=  (1u << pin); }

// Read input
inline bool GPIO_Read (GPIO_TypeDef* port, uint8_t pin) {
    return (port->IDR >> pin) & 1u;
}

// Inject a pin state (simulator only — models external hardware driving a pin)
inline void GPIO_Inject(GPIO_TypeDef* port, uint8_t pin, bool high) {
    if (high) port->IDR |=  (1u << pin);
    else      port->IDR &= ~(1u << pin);
}
