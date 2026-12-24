#include "stm32f401xe.h"
#include <stdbool.h>

static volatile bool enablePWM = false;
static volatile bool waitEnd = true;

void initializeMCU(void) {
    // Enable HSI (16 MHz)
    RCC -> CR |= (1UL << 0);
    while (!(RCC -> CR & (1UL << 1))) {} // Wait until HSI is ready
    // Disable PLL
    RCC -> CR &= ~(1UL << 24);
    while (RCC->CR & (1UL << 25)) {} // Wait until PLL is disabled
    // Configure FLASH
    // 2 wait states, instruction cache, data cache and prefetch enabled
    FLASH -> ACR = 0x702UL;
    // Configure PLL
    // PLLM = 16; PLLN = 336; PLLP = 4; PLLQ = 7; PLL source = HSI
    RCC -> PLLCFGR = (16UL) | (336UL << 6) | (1UL << 16) | (7UL << 24);
    // 5. Configure bus prescalers
    // AHB  = /1 (84MHz); APB1 = /2 (42MHz); APB2 = /1 (84MHz)
    RCC -> CFGR &= ~((7UL << 10) | (7UL << 13));
    RCC -> CFGR |= (4UL << 10);
    // Enable PLL
    RCC -> CR |= (1UL << 24);
    while (!(RCC -> CR & (1UL << 25))) {} // Wait until PLL is ready
    // Select PLL as system clock
    RCC -> CFGR &= ~(3UL << 0);
    RCC -> CFGR |= (2UL << 0);
    // Wait until PLL is selected
    while (((RCC -> CFGR >> 2) & 3UL) != 2UL) {}
}

void changeDuty(int duty) {
    if (duty > 1000) duty = 1000;
    else if (duty < 0) duty = 0;

    TIM3 -> CCR2 = duty; // Setting the compare register as duty
}

void waitStart(void) {
    waitEnd = false;
    TIM4 -> CNT = 0; // Resetting the count
    TIM4 -> CR1 |= (1UL << 0); // Turn on the timer
    while (!waitEnd) {}; // Waiting for 10ms
    TIM4 -> CR1 &= ~(1UL << 0); // Turn off the timer
}

void EXTI9_5_IRQHandler(void) {
    EXTI -> PR = (0x1UL << 6); // Clearing the interrupt flag
    enablePWM = !enablePWM; // Toggling the flag
}

void TIM4_IRQHandler(void) {
    TIM4 -> SR &= ~(1UL << 0); // Clearing interrupt flag
    waitEnd = true;
}

int main(void) {
    initializeMCU();

    /* CLOCKS */
    RCC -> AHB1ENR |= (0x1UL << 2); // GPIO clock
    RCC -> APB2ENR |= (0x1UL << 14); // EXTI clock
    RCC -> APB1ENR |= (3UL << 1); // TIM3 and TIM4 clock


    /* OUTPUTS */
    // PC7 AS TIMER OUTPUT
    GPIOC -> MODER &= ~(0x3UL << 14);
    GPIOC -> MODER |=  (0x2UL << 14); // Alternate function
    GPIOC -> AFR[0] &= ~(0xFUL << 28);
    GPIOC -> AFR[0] |= (0x2UL << 28); // TIM3_CH2 as alternate function
    GPIOC -> OTYPER &= ~(1UL << 7); // Push-pull
    GPIOC -> OSPEEDR &= ~(0x3UL << 14);
    GPIOC -> OSPEEDR |=  (0x3UL << 14); // Very high output speed


    /* TIMERS */
    // TIM3 AS PWM SOURCE
    TIM3 -> PSC = 83; // Prescaler gives 1MHz
    TIM3 -> ARR = 999; // ARR sets so that timer operates on 1kHz
    TIM3 -> CR1 |= 0x1UL << 7; // Enabling auto-reload prefetch
    TIM3 -> CCMR1 &= ~(3UL << 8); // Output mode
    TIM3 -> CCMR1 &= ~(7UL << 12); // Clear OC2M
    TIM3 -> CCMR1 |= (7UL << 12); // PWM mode 2
    TIM3 -> CCMR1 |= (1UL << 11); // Preload enable
    TIM3 -> CCR2 = 0; // Setting the compare register to 0 (PWM → GND)
    TIM3 -> CCER |= (0x1UL << 4); // Enabling CH2 output
    TIM3 -> EGR = 0x1UL; // Update registers
    TIM3 -> CR1 |= 0x1UL; // Starting the counter

    // TIM4 AS ONE SECOND DELAY
    TIM4 -> PSC = 8399; // Prescaler gives 100Hz
    TIM4 -> ARR = 99; // 100Hz → 10ms
    TIM4 -> EGR |= 1UL; // Update event
    TIM4 -> SR = 0; // Clearing status flags
    TIM4 -> DIER |= 0x1UL; // Enabling interrupts


    /* INPUTS */
    // INPUT C6
    GPIOC -> MODER &= ~(0x3UL << 12); // Input mode
    GPIOC -> PUPDR &= ~(0x3UL << 12);
    GPIOC -> PUPDR |= (0x1UL << 12); // Pull-up


    /* INTERRUPTS */
    // CONNECTING INTERRUPTS
    SYSCFG -> EXTICR[1] &= ~(0xFUL << 8);
    SYSCFG -> EXTICR[1] |= (0x2UL << 8);

    // ENABLING INTERRUPTS
    EXTI -> IMR &= ~(0x1UL << 6);
    EXTI -> IMR |= (0x1UL << 6);
    EXTI -> RTSR &= ~(0x1UL << 6);
    EXTI -> FTSR &= ~(0x1UL << 6);
    EXTI -> FTSR |= (0x1UL << 6);
    EXTI -> PR = (0x1UL << 6);

    // TELLING THE CPU HOW TO HANDLE INTERRUPTS
    NVIC_EnableIRQ(EXTI9_5_IRQn);
    NVIC_EnableIRQ(TIM4_IRQn);


    while (1) {
        if (!enablePWM) {
            changeDuty(0);
            __WFI();
        }

        for (int i = 0; enablePWM && i <= 100; i++) {
            changeDuty(10 * i);
            waitStart();
        }
        for (int i = 100; enablePWM && i >= 0; i--) {
            changeDuty(10 * i);
            waitStart();
        }
    }

    return 0;
}