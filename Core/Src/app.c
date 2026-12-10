/**
 * @file    app.c
 * @brief   Application controller and arbitration (section 4).
 */
#include "app.h"
#include "buzzer.h"
#include "leds.h"
#include "log.h"

static bool s_emergency;   /* CO2 above threshold (with hysteresis, decided by R4) */
static bool s_silenced;    /* long press silenced the emergency buzzer */

static const char *src_name(app_src_t src)
{
    return (src == APP_SRC_USB) ? LOG_CMD : LOG_BTN;
}

static const char *act_name(app_action_t act)
{
    switch (act) {
    case APP_ACT_MODE_A: return "MODE A";
    case APP_ACT_MODE_B: return "MODE B";
    default:             return "STOP";
    }
}

void app_init(void)
{
    s_emergency = false;
    s_silenced  = false;
    button_init();
    buzzer_init();
    leds_init();
}

void app_step(uint32_t now)
{
    btn_event_t ev = button_poll(now);
    if (ev != BTN_EV_NONE) {
        app_on_button(ev, now);
    }
    buzzer_update(now);
    leds_update(now);      /* right after the buzzer: keeps LED1 in sync */
}

app_result_t app_request(app_src_t src, app_action_t act, uint32_t now)
{
    if (s_emergency) {
        /* Rule 1: nothing but the long press may touch the emergency */
        log_event(src_name(src), "%s IGNORED (CO2 ALARM)", act_name(act));
        return APP_IGNORED_CO2;
    }

    switch (act) {
    case APP_ACT_MODE_A: buzzer_start(BUZ_MODE_A, now); break;
    case APP_ACT_MODE_B: buzzer_start(BUZ_MODE_B, now); break;
    default:             buzzer_stop();                 break;
    }
    return APP_OK;
}

void app_on_button(btn_event_t ev, uint32_t now)
{
    switch (ev) {
    case BTN_EV_SINGLE_CLICK: (void)app_request(APP_SRC_BUTTON, APP_ACT_MODE_A, now); break;
    case BTN_EV_DOUBLE_CLICK: (void)app_request(APP_SRC_BUTTON, APP_ACT_MODE_B, now); break;
    case BTN_EV_TRIPLE_CLICK: (void)app_request(APP_SRC_BUTTON, APP_ACT_STOP,   now); break;

    case BTN_EV_LONG_PRESS:
        if (s_emergency && !s_silenced) {
            s_silenced = true;
            buzzer_stop();             /* LED3 stays on */
            log_event(LOG_CO2, "BUZZER SILENCED BY LONG_PRESS");
        } else {
            log_event(LOG_BTN, "LONG_PRESS IGNORED (NO ACTIVE ALARM)");
        }
        break;

    default:
        break;
    }
}

void app_set_emergency(bool active, uint32_t now)
{
    if (active == s_emergency) {
        return;
    }
    s_emergency = active;
    leds_set_emergency(active);

    if (active) {
        s_silenced = false;
        buzzer_start(BUZ_MODE_EMERGENCY, now);   /* overrides Mode A/B */
    } else {
        /* Back to rest; the previous mode is NOT resumed */
        s_silenced = false;
        buzzer_stop();
    }
}

bool app_emergency_active(void)   { return s_emergency; }
bool app_emergency_silenced(void) { return s_silenced; }
