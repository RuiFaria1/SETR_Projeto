/**
 * @file    button.c
 * @brief   R1 - debounced button and click / long-press classification.
 *
 * Gesture state machine (see report for the diagram):
 *
 *   IDLE ──press──> PRESSED ──held >= LONG──> LONG_HELD ──release──> IDLE
 *                     │  ▲                     (emits LONG_PRESS once)
 *              release│  │press (< WINDOW)
 *                     ▼  │
 *                    WAIT_NEXT ──no press for WINDOW──> IDLE
 *                                (emits SINGLE/DOUBLE/TRIPLE by click count)
 *
 * - A long press is never also counted as a click.
 * - Clicks pending when a long press starts are discarded (logged).
 * - 4 or more clicks are reported as TRIPLE and logged.
 */
#include "button.h"
#include "app_config.h"
#include "log.h"
#include "test_pin.h"
#include "main.h"

#define BTN_PORT  GPIOA
#define BTN_PIN   GPIO_PIN_0   /* User button on the Discovery: active high */

typedef enum { G_IDLE, G_PRESSED, G_LONG_HELD, G_WAIT_NEXT } gesture_state_t;

/* Shared with the ISR: only written there, read/cleared in a short critical section */
static volatile uint8_t  s_edge_pending;
static volatile uint32_t s_last_edge_tick;

/* Main-loop only */
static uint8_t          s_stable_level;   /* debounced level, 1 = pressed */
static gesture_state_t  s_state;
static uint32_t         s_press_tick;
static uint32_t         s_release_tick;
static uint8_t          s_clicks;
static uint32_t         s_press_count;

static inline uint8_t read_pin(void)
{
    return (HAL_GPIO_ReadPin(BTN_PORT, BTN_PIN) == GPIO_PIN_SET) ? 1u : 0u;
}

void button_init(void)
{
    /* CubeMX configures PA0 for rising edge only; we need both edges so the
     * release is also seen. Done here (not in MX_GPIO_Init) so regenerating
     * the code does not undo it. */
    GPIO_InitTypeDef gpio = {0};
    gpio.Pin  = BTN_PIN;
    gpio.Mode = GPIO_MODE_IT_RISING_FALLING;
    gpio.Pull = GPIO_NOPULL;            /* external pull-down on the board */
    HAL_GPIO_Init(BTN_PORT, &gpio);

    s_stable_level = read_pin();
    s_state        = G_IDLE;
    s_clicks       = 0u;
    s_edge_pending = 0u;
}

void button_on_edge_isr(void)
{
    TP1_HIGH();                         /* latency measurement start */
    s_last_edge_tick = HAL_GetTick();
    s_edge_pending   = 1u;
}

/* Returns 1, the new level and the time of the last edge when a debounced
 * change is accepted. */
static uint8_t debounce(uint32_t now, uint8_t *new_level, uint32_t *edge_tick)
{
    uint8_t  pending;
    uint32_t last_edge;

    __disable_irq();
    pending   = s_edge_pending;
    last_edge = s_last_edge_tick;
    __enable_irq();

    if (!pending) {
        /* Safety net: if an edge was ever missed, the level still differs. */
        if (read_pin() == s_stable_level) {
            return 0u;
        }
        __disable_irq();
        s_edge_pending   = 1u;
        s_last_edge_tick = now;
        __enable_irq();
        return 0u;
    }

    if ((uint32_t)(now - last_edge) < BTN_DEBOUNCE_MS) {
        return 0u;                      /* still bouncing */
    }

    __disable_irq();
    /* Only clear if no new edge arrived meanwhile */
    if (s_last_edge_tick == last_edge) {
        s_edge_pending = 0u;
    }
    __enable_irq();

    uint8_t level = read_pin();
    if (level == s_stable_level) {
        return 0u;                      /* glitch: went back to the same level */
    }
    s_stable_level = level;
    *new_level = level;
    *edge_tick = last_edge;
    return 1u;
}

static btn_event_t classify(uint8_t clicks)
{
    switch (clicks) {
    case 1:  return BTN_EV_SINGLE_CLICK;
    case 2:  return BTN_EV_DOUBLE_CLICK;
    default:
        if (clicks > 3u) {
            log_event(LOG_BTN, "%u CLICKS -> TRIPLE_CLICK", (unsigned)clicks);
        }
        return BTN_EV_TRIPLE_CLICK;
    }
}

btn_event_t button_poll(uint32_t now)
{
    btn_event_t ev = BTN_EV_NONE;
    uint8_t  level     = 0u;
    uint32_t edge_tick = now;   /* time of the accepted edge (not now - debounce) */
    uint8_t  changed   = debounce(now, &level, &edge_tick);

    if (changed && level) {
        s_press_count++;
    }

    switch (s_state) {
    case G_IDLE:
        if (changed && level) {
            s_press_tick = edge_tick;
            s_clicks     = 0u;
            s_state      = G_PRESSED;
        }
        break;

    case G_PRESSED:
        if (changed && !level) {
            if (s_clicks < 255u) {
                s_clicks++;
            }
            s_release_tick = edge_tick;
            s_state        = G_WAIT_NEXT;
        } else if ((uint32_t)(now - s_press_tick) >= BTN_LONG_PRESS_MS) {
            if (s_clicks > 0u) {
                log_event(LOG_BTN, "%u PENDING CLICKS DISCARDED BY LONG_PRESS",
                          (unsigned)s_clicks);
            }
            s_clicks = 0u;
            ev       = BTN_EV_LONG_PRESS;
            s_state  = G_LONG_HELD;
        }
        break;

    case G_LONG_HELD:
        if (changed && !level) {
            s_state = G_IDLE;
        }
        break;

    case G_WAIT_NEXT:
        if (changed && level) {
            s_press_tick = edge_tick;
            s_state      = G_PRESSED;
        } else if ((uint32_t)(now - s_release_tick) >= BTN_CLICK_WINDOW_MS) {
            ev       = classify(s_clicks);
            s_clicks = 0u;
            s_state  = G_IDLE;
        }
        break;
    }

    if (ev != BTN_EV_NONE) {
        log_event(LOG_BTN, "%s", button_event_name(ev));
    }
    return ev;
}

uint32_t button_press_count(void)
{
    return s_press_count;
}

const char *button_event_name(btn_event_t ev)
{
    switch (ev) {
    case BTN_EV_SINGLE_CLICK: return "SINGLE_CLICK";
    case BTN_EV_DOUBLE_CLICK: return "DOUBLE_CLICK";
    case BTN_EV_TRIPLE_CLICK: return "TRIPLE_CLICK";
    case BTN_EV_LONG_PRESS:   return "LONG_PRESS";
    default:                  return "NONE";
    }
}
