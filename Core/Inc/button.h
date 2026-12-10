/**
 * @file    button.h
 * @brief   R1 - button reading, software debounce and pattern detection.
 *
 * Two layers, both non-blocking:
 *  1. Debounce: the EXTI ISR (both edges) only timestamps the edge and sets a
 *     flag. The main loop accepts a new level once the pin has been quiet for
 *     BTN_DEBOUNCE_MS.
 *  2. Gesture state machine: turns debounced press/release into
 *     SINGLE / DOUBLE / TRIPLE click or LONG press.
 */
#ifndef BUTTON_H
#define BUTTON_H

#include <stdint.h>

typedef enum {
    BTN_EV_NONE = 0,
    BTN_EV_SINGLE_CLICK,
    BTN_EV_DOUBLE_CLICK,
    BTN_EV_TRIPLE_CLICK,   /* also 4+ clicks */
    BTN_EV_LONG_PRESS
} btn_event_t;

void        button_init(void);

/** Call every main-loop iteration. Returns at most one event per call. */
btn_event_t button_poll(uint32_t now);

/** To be called from HAL_GPIO_EXTI_Callback (ISR context). */
void        button_on_edge_isr(void);

/** Number of debounced presses seen since reset (event-loss metric). */
uint32_t    button_press_count(void);

const char *button_event_name(btn_event_t ev);

#endif /* BUTTON_H */
