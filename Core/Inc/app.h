#ifndef APP_H
#define APP_H

#include <stdint.h>
#include "button.h"

void app_on_button(button_event_t ev, uint32_t now);
void app_set_emergency(uint8_t on, uint32_t now);

#endif /* APP_H */
