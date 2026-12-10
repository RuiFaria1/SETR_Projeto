/**
 * @file    leds.h
 * @brief   R3 - LED1 (buzzer sync), LED2 (activity bursts), LED3 (CO2 emergency).
 *
 * LED1 and LED2 have an AUTO behaviour that USB commands (R4) can override
 * with leds_force(). LED3 only follows the emergency state.
 */
#ifndef LEDS_H
#define LEDS_H

#include <stdint.h>
#include <stdbool.h>

typedef enum { LED_ID_1 = 0, LED_ID_2, LED_ID_COUNT } led_id_t;
typedef enum { LED_AUTO = 0, LED_FORCE_ON, LED_FORCE_OFF } led_ctrl_t;

void       leds_init(void);

/** Call every main-loop iteration, right after buzzer_update(). */
void       leds_update(uint32_t now);

/** LED1/LED2 ON | OFF | AUTO (USB commands). */
void       leds_force(led_id_t id, led_ctrl_t ctrl);
led_ctrl_t leds_get_ctrl(led_id_t id);

/** LED3: on while the CO2 emergency is active. */
void       leds_set_emergency(bool on);

/** Current physical state (for STATUS). */
bool       leds_is_on(led_id_t id);
bool       leds_emergency_is_on(void);

#endif /* LEDS_H */
