#ifndef BUTTON_H
#define BUTTON_H

#include <stdint.h>

typedef enum
{
    BTN_EV_NONE = 0,
    BTN_EV_SINGLE,
    BTN_EV_DOUBLE,
    BTN_EV_TRIPLE,
    BTN_EV_LONG
} button_event_t;

void button_init(void);
button_event_t button_update(uint32_t now);
void button_on_edge_isr(void);

#endif /* BUTTON_H */
