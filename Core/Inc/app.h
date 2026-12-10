/**
 * @file    app.h
 * @brief   Application controller: turns events from the three control
 *          sources (button, USB commands, CO2) into actions on the buzzer
 *          and LEDs, applying the priority rules of section 4:
 *            1. CO2 emergency  2. USB commands  3. Button
 *
 * R4 code (USB parser, CO2 monitor) should only call the functions below,
 * never the buzzer/LED modules directly for mode changes, so that every
 * arbitration decision is made (and logged) in one place.
 */
#ifndef APP_H
#define APP_H

#include <stdint.h>
#include <stdbool.h>
#include "button.h"

typedef enum { APP_SRC_BUTTON = 0, APP_SRC_USB } app_src_t;
typedef enum { APP_ACT_MODE_A = 0, APP_ACT_MODE_B, APP_ACT_STOP } app_action_t;
typedef enum { APP_OK = 0, APP_IGNORED_CO2 } app_result_t;

void         app_init(void);

/** One main-loop step for the R1-R3 part. */
void         app_step(uint32_t now);

/** Button event -> action (called by app_step). */
void         app_on_button(btn_event_t ev, uint32_t now);

/** MODE A / MODE B / STOP from any source. */
app_result_t app_request(app_src_t src, app_action_t act, uint32_t now);

/** CO2 monitor (R4) reports entering/leaving the emergency state. */
void         app_set_emergency(bool active, uint32_t now);
bool         app_emergency_active(void);
bool         app_emergency_silenced(void);

#endif /* APP_H */
