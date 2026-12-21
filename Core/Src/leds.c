#include "leds.h"
#include "main.h"
#include "buzzer.h"

#define LED2_BLINK_MS   100     // 5Hz: 100ms on, 100ms off
#define LED2_BURST_MS   1000    // Blink for 1 second
#define LED2_REPEAT_MS  3000    // every 3 seconds of buzzer being active

static uint8_t  led2_buzzer_was_active = 0;   // Buzzer state in the previous call
static uint32_t led2_active_start = 0;        // When the buzzer became active

// Override setting of each LED
static led_ctrl_t led1_ctrl = LED_AUTO;
static led_ctrl_t led2_ctrl = LED_AUTO;


// Decides the final LED state
static uint8_t leds_apply_ctrl(led_ctrl_t ctrl, uint8_t auto_on)
{
    if (ctrl == LED_FORCE_ON)
        return 1;
    if (ctrl == LED_FORCE_OFF)
        return 0;
    return auto_on;
}

void leds_init(void)
{
}


// Overrides LED1 or LED2
void leds_set_ctrl(uint8_t led, led_ctrl_t ctrl)
{
    if (led == 1)
        led1_ctrl = ctrl;
    else if (led == 2)
        led2_ctrl = ctrl;
}


// Turns the emergency LED on or off
void leds_set_emergency(uint8_t on)
{
    HAL_GPIO_WritePin(LED3_GPIO_Port, LED3_Pin, on ? GPIO_PIN_SET : GPIO_PIN_RESET);
}

// Called after buzzer_update() so the LEDs change at the same time as the buzzer
void leds_update(uint32_t now)
{
    // LED1 follows the buzzer on/off
    uint8_t led1_on = leds_apply_ctrl(led1_ctrl, buzzer_is_on_phase());
    HAL_GPIO_WritePin(LED1_GPIO_Port, LED1_Pin, led1_on ? GPIO_PIN_SET : GPIO_PIN_RESET);

    // LED2: 1 second burst at 5Hz when the buzzer starts, repeated every 3 seconds while it stays active
    uint8_t active = buzzer_is_active();
    uint8_t led2_on = 0;

    // Detect the moment the buzzer goes from stopped to active and save that time
    if (active && !led2_buzzer_was_active)
        led2_active_start = now;
    led2_buzzer_was_active = active;

    if (active)
    {
    	// Time since the buzzer started in the 3 second window
        uint32_t t = (now - led2_active_start) % LED2_REPEAT_MS;

        // Blink only in the first second of each beep
        if (t < LED2_BURST_MS)
            led2_on = ((t / LED2_BLINK_MS) % 2) == 0;
    }

    led2_on = leds_apply_ctrl(led2_ctrl, led2_on);
    HAL_GPIO_WritePin(LED2_GPIO_Port, LED2_Pin, led2_on ? GPIO_PIN_SET : GPIO_PIN_RESET);
}
