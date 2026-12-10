/**
 * @file    leds.c
 * @brief   R3 - LED behaviour.
 *
 * LED1 (PD12, green): copies the buzzer on/off phase. It is updated in the
 *   same loop iteration in which the buzzer changes phase, so the skew is a
 *   few microseconds (requirement: <= 5 ms). Off when the buzzer is idle.
 *   Follows the pattern even when the buzzer is muted (BUZ OFF).
 *
 * LED2 (PD13, orange): computed directly from the time since the buzzer was
 *   activated, so it can never drift:
 *     t = (now - activation) mod 3000 ms
 *     on  if t < 1000 ms and (t / 100) is even   -> 5 Hz for 1 s every 3 s
 *   A new activation (e.g. Mode A replaced by Mode B) restarts the burst.
 *
 * LED3 (PD14, red): emergency indicator.
 */
#include "leds.h"
#include "buzzer.h"
#include "app_config.h"
#include "log.h"
#include "main.h"

typedef struct {
    GPIO_TypeDef *port;
    uint16_t      pin;
    led_ctrl_t    ctrl;
    bool          state;   /* last value written */
} led_t;

static led_t s_led[LED_ID_COUNT] = {
    { LED1_GPIO_Port, LED1_Pin, LED_AUTO, false },
    { LED2_GPIO_Port, LED2_Pin, LED_AUTO, false },
};
static bool s_emerg;

static void write_led(led_t *l, bool on)
{
    if (l->state != on) {
        l->state = on;
        HAL_GPIO_WritePin(l->port, l->pin, on ? GPIO_PIN_SET : GPIO_PIN_RESET);
    }
}

void leds_init(void)
{
    for (int i = 0; i < LED_ID_COUNT; i++) {
        s_led[i].ctrl  = LED_AUTO;
        s_led[i].state = false;
        HAL_GPIO_WritePin(s_led[i].port, s_led[i].pin, GPIO_PIN_RESET);
    }
    s_emerg = false;
    HAL_GPIO_WritePin(LED3_GPIO_Port, LED3_Pin, GPIO_PIN_RESET);
}

static bool led1_auto(void)
{
    return buzzer_phase_on();
}

static bool led2_auto(uint32_t now)
{
    if (buzzer_get_mode() == BUZ_MODE_IDLE) {
        return false;
    }
    uint32_t t = (uint32_t)(now - buzzer_activation_tick()) % LED2_BURST_PERIOD_MS;
    if (t >= LED2_BURST_MS) {
        return false;
    }
    return ((t / LED2_BLINK_HALF_MS) % 2u) == 0u;
}

static bool resolve(led_ctrl_t ctrl, bool auto_value)
{
    switch (ctrl) {
    case LED_FORCE_ON:  return true;
    case LED_FORCE_OFF: return false;
    default:            return auto_value;
    }
}

void leds_update(uint32_t now)
{
    write_led(&s_led[LED_ID_1], resolve(s_led[LED_ID_1].ctrl, led1_auto()));
    write_led(&s_led[LED_ID_2], resolve(s_led[LED_ID_2].ctrl, led2_auto(now)));
}

void leds_force(led_id_t id, led_ctrl_t ctrl)
{
    if (id >= LED_ID_COUNT) {
        return;
    }
    s_led[id].ctrl = ctrl;
    log_event(LOG_LED, "LED%d %s", (int)id + 1,
              ctrl == LED_FORCE_ON ? "ON" : ctrl == LED_FORCE_OFF ? "OFF" : "AUTO");
}

led_ctrl_t leds_get_ctrl(led_id_t id)
{
    return (id < LED_ID_COUNT) ? s_led[id].ctrl : LED_AUTO;
}

void leds_set_emergency(bool on)
{
    s_emerg = on;
    HAL_GPIO_WritePin(LED3_GPIO_Port, LED3_Pin, on ? GPIO_PIN_SET : GPIO_PIN_RESET);
}

bool leds_is_on(led_id_t id)       { return (id < LED_ID_COUNT) && s_led[id].state; }
bool leds_emergency_is_on(void)    { return s_emerg; }
