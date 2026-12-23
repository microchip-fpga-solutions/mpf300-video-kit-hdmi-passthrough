#ifndef HDMI_GLOBALS_H
#define HDMI_GLOBALS_H

#include <stdint.h>

extern uint8_t g_last_color_depth;
extern uint8_t g_ext_irq;

void bridge_reset_prev_values(void);

#endif
