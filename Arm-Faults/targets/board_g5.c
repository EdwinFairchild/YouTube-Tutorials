#include "board.h"

#define RCC_AHB4ENR (*(volatile unsigned int *)0x44020C94)
#define GPIOB_MODER (*(volatile unsigned int *)0x46000400)
#define GPIOB_ODR   (*(volatile unsigned int *)0x46000414)
#define GPIOC_MODER (*(volatile unsigned int *)0x46000800)
#define GPIOG_MODER (*(volatile unsigned int *)0x46001800)
#define GPIOG_ODR   (*(volatile unsigned int *)0x46001814)

// The NUCLEO-G564RE user LED is on PG3 through SB30 (the default) or PB15 through SB31.
// Drive both so it works with either solder bridge.

// B1 on PC13, high when pressed
const volatile uint32_t *const button_idr = (const volatile uint32_t *)0x46000810;
const uint32_t button_mask = 1U << 13;

// Follows the LED pin, 0 or 1, so a debugger can trace it by name.
volatile uint8_t led_on;

void enable_led(void)
{
    // Enable GPIOB and GPIOG clocks
    RCC_AHB4ENR |= (1U << 10) | (1U << 15);
    (void)RCC_AHB4ENR; // Clock enable delay

    // Configure PB15 as output (bits 31:30 = 01)
    GPIOB_MODER &= ~(3U << 30);
    GPIOB_MODER |=  (1U << 30);

    // Configure PG3 as output (bits 7:6 = 01)
    GPIOG_MODER &= ~(3U << 6);
    GPIOG_MODER |=  (1U << 6);
}

void toggle_led(void)
{
    GPIOB_ODR ^= (1U << 15); // Toggle LED
    GPIOG_ODR ^= (1U << 3);
    led_on = (GPIOG_ODR >> 3) & 1U;
    for (volatile uint32_t count = 0; count < 1000000; count++);
}

void enable_button(void)
{
    // Enable GPIOC clock
    RCC_AHB4ENR |= (1U << 11);
    (void)RCC_AHB4ENR; // Clock enable delay

    // Configure PC13 as input (bits 27:26 = 00)
    GPIOC_MODER &= ~(3U << 26);
}
