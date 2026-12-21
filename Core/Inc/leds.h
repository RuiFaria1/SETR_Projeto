#ifndef LEDS_H
#define LEDS_H

#include <stdint.h>

typedef enum
{
    LED_AUTO = 0,       // LED follows its normal behaviour
    LED_FORCE_ON,
    LED_FORCE_OFF
} led_ctrl_t;

void leds_init(void);
void leds_update(uint32_t now);
void leds_set_ctrl(uint8_t led, led_ctrl_t ctrl);   // LED1 / LED2
void leds_set_emergency(uint8_t on);                // LED3

#endif /* LEDS_H */
