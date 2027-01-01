#pragma once

#include <stdint.h>

// The only chip-specific code. Each file in targets/ chooses an implementation.
void enable_led(void);
void toggle_led(void);
void enable_button(void);

// Default_Handler polls these to leave a fault. The button is pressed when (*button_idr & button_mask) is nonzero.
// They are const so they stay in flash, where a crash cannot corrupt them.
extern const volatile uint32_t *const button_idr;
extern const uint32_t button_mask;
