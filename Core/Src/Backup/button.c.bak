#include "button.h"
#include "main.h"

#define DEBOUNCE_MS 30
#define CLICK_GAP_MS    400     // Max time between release and next press to count as the same sequence
#define LONG_PRESS_MS   1000    // Hold time for a long press

typedef enum
{
    BTN_ST_IDLE = 0,
    BTN_ST_PRESSED,
    BTN_ST_WAIT_NEXT,
    BTN_ST_LONG_HELD
} button_state_t;

static volatile uint32_t button_edge_tick = 0;    // Time of the last edge (set by the ISR)
static volatile uint8_t  button_edge_flag = 0;    // 1 when the ISR saw an edge

static GPIO_PinState button_stable_level = GPIO_PIN_RESET;    // Last debounced level of the button

static button_state_t button_state = BTN_ST_IDLE;
static uint32_t button_press_tick = 0;      // When the current press started
static uint32_t button_release_tick = 0;    // When the last release happened
static uint8_t  button_click_count = 0;     // Clicks in the current sequence

void button_init(void)
{
    button_stable_level = HAL_GPIO_ReadPin(GPIOA, GPIO_PIN_0);
}

button_event_t button_update(uint32_t now)
{
    button_event_t ev = BTN_EV_NONE;
    uint8_t  pressed_edge = 0;     // 1 = debounced press happened in this call
    uint8_t  released_edge = 0;    // 1 = debounced release happened in this call
    uint8_t  flag;
    uint32_t edge_tick;

    // short critical section
    __disable_irq();
    flag = button_edge_flag;
    edge_tick = button_edge_tick;
    __enable_irq();

    if (flag && (now - edge_tick) >= DEBOUNCE_MS)
    {
        // Clear the flag, but only if no new edge arrived since the snapshot
        __disable_irq();
        if (button_edge_tick == edge_tick)
            button_edge_flag = 0;
        __enable_irq();

        GPIO_PinState level = HAL_GPIO_ReadPin(GPIOA, GPIO_PIN_0);

        // Only a change of the stable level counts as a real edge
        if (level != button_stable_level)
        {
            button_stable_level = level;

            if (level == GPIO_PIN_SET)
                pressed_edge = 1;
            else
                released_edge = 1;
        }
    }

    // State machine: runs every call so the timeouts are checked even without edges
    switch (button_state)
    {
        // IDLE -> PRESSED: press / press_time = t; clicks = 0
        case BTN_ST_IDLE:
            if (pressed_edge)
            {
                button_press_tick = edge_tick;
                button_click_count = 0;
                button_state = BTN_ST_PRESSED;
            }
            break;

        // PRESSED -> WAIT_NEXT: release / clicks++; release_time = t
        // PRESSED -> LONG_HELD: held >= LONG_PRESS_MS / emit LONG; clicks = 0
        case BTN_ST_PRESSED:
            if (released_edge)
            {
                button_click_count++;
                button_release_tick = edge_tick;
                button_state = BTN_ST_WAIT_NEXT;
            }
            else if ((now - button_press_tick) >= LONG_PRESS_MS)
            {
                ev = BTN_EV_LONG;
                button_click_count = 0;
                button_state = BTN_ST_LONG_HELD;
            }
            break;

        // WAIT_NEXT -> PRESSED: press / press_time = t (clicks kept)
        // WAIT_NEXT -> IDLE: CLICK_GAP_MS / emit SINGLE, DOUBLE or TRIPLE (log if >= 4)
        case BTN_ST_WAIT_NEXT:
            if (pressed_edge)
            {
                button_press_tick = edge_tick;
                button_state = BTN_ST_PRESSED;
            }
            else if ((now - button_release_tick) >= CLICK_GAP_MS)
            {
                if (button_click_count == 1)
                    ev = BTN_EV_SINGLE;
                else if (button_click_count == 2)
                    ev = BTN_EV_DOUBLE;
                else
                    ev = BTN_EV_TRIPLE;

                if (button_click_count >= 4)
                {
                    // TODO: log it (no log output set up yet: no UART / SWV)
                }

                button_state = BTN_ST_IDLE;
            }
            break;

        // LONG_HELD -> IDLE: release / nothing
        case BTN_ST_LONG_HELD:
            if (released_edge)
                button_state = BTN_ST_IDLE;
            break;
    }

    return ev;
}

void button_on_edge_isr(void)
{
    button_edge_tick = HAL_GetTick();
    button_edge_flag = 1;
}
