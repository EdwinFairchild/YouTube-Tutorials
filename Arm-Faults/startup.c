/* STM32G474RE fault tutorial, adapted from the BKPT HIL fault fixture. */
#include <stdint.h>

#define SCB_CCR    (*(volatile uint32_t *)0xE000ED14u)
#define SCB_SHCSR  (*(volatile uint32_t *)0xE000ED24u)
#define SCB_CPACR  (*(volatile uint32_t *)0xE000ED88u)

uint32_t g_psp_stack[128] __attribute__((aligned(8), used));

void configure_faults(uint32_t request)
{
    SCB_CCR |= (1u << 4) | (1u << 3);  // Trap divide by zero and unaligned access.
    SCB_CPACR |= 0xfu << 20;           // Enable the floating-point unit.

    if (request == 8)
        SCB_SHCSR &= ~(7u << 16);
    else
        SCB_SHCSR |= 7u << 16;
}

int main(void);
extern uint32_t _sidata, _sdata, _edata, _sbss, _ebss, _estack;

void Default_Handler(void) { for (;;) { } }

void Reset_Handler(void) {
    uint32_t *src = &_sidata, *dst = &_sdata;
    while (dst < &_edata) *dst++ = *src++;
    for (dst = &_sbss; dst < &_ebss; dst++) *dst = 0;
    main();
    for (;;) { }
}

__attribute__((section(".isr_vector"), used))
static void (* const vectors[16])(void) = {
    (void (*)(void))((uintptr_t)&_estack),
    Reset_Handler,
    Default_Handler,
    Default_Handler,
    Default_Handler,
    Default_Handler,
    Default_Handler,
    Default_Handler,
    0, 0, 0,
    Default_Handler,
    Default_Handler,
    0,
    Default_Handler,
    Default_Handler,
};
