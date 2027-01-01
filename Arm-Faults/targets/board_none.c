#include "board.h"

// For targets without a verified LED or button. The fault cases do not need them.
// A zero mask never reads as pressed, so Default_Handler loops until an external reset.
const uint32_t button_mask = 0;
const volatile uint32_t *const button_idr = &button_mask;

void enable_led(void) { }
void toggle_led(void) { }
void enable_button(void) { }
