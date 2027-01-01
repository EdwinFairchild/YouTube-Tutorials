#include "board.h"

#define RCC_AHB2ENR (*(volatile unsigned int *)0x4002104C)
#define GPIOA_MODER (*(volatile unsigned int *)0x48000000)
#define GPIOA_ODR   (*(volatile unsigned int *)0x48000014)
#define GPIOC_MODER (*(volatile unsigned int *)0x48000800)

// B1 on PC13, high when pressed
const volatile uint32_t *const button_idr = (const volatile uint32_t *)0x48000810;
const uint32_t button_mask = 1U << 13;

// Follows the LED pin, 0 or 1, so a debugger can trace it by name.
volatile uint8_t led_on;

void enable_led(void)
{
    // Enable GPIOA clock
    RCC_AHB2ENR |= (1U << 0);
    (void)RCC_AHB2ENR; // Clock enable delay

    // Configure PA5 as output (bits 11:10 = 01)
    GPIOA_MODER &= ~(3U << 10);
    GPIOA_MODER |=  (1U << 10);
}

void toggle_led(void)
{
    GPIOA_ODR ^= (1U << 5); // Toggle LED
    led_on = (GPIOA_ODR >> 5) & 1U;
    for (volatile uint32_t count = 0; count < 250000; count++);
}

void enable_button(void)
{
    // Enable GPIOC clock
    RCC_AHB2ENR |= (1U << 2);
    (void)RCC_AHB2ENR; // Clock enable delay

    // Configure PC13 as input (bits 27:26 = 00)
    GPIOC_MODER &= ~(3U << 26);
}
