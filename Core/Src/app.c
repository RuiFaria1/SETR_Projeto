#include "app.h"
#include "main.h"
#include "buzzer.h"
#include "leds.h"

typedef enum
{
	APP_NORMAL,
	APP_EMERGENCY,
	APP_EMERGENCY_SILENCED
} app_state_t;

static app_state_t app_state = APP_NORMAL;

void app_on_button(button_event_t ev, uint32_t now)
{
	// Return if no button event
	if(ev == BTN_EV_NONE)
		return;

	switch(app_state)
	{
	case APP_NORMAL:
		switch (ev)
		{
			case BTN_EV_SINGLE:
				buzzer_start(BUZZER_MODE_A, now);
				break;

			case BTN_EV_DOUBLE:
				buzzer_start(BUZZER_MODE_B, now);
				break;

			case BTN_EV_TRIPLE:
				buzzer_stop();

				break;

			default: break;
	  }
		break;

	case APP_EMERGENCY:
		if (ev == BTN_EV_LONG)
		{
			buzzer_stop();
			app_state = APP_EMERGENCY_SILENCED;
		}
		else
		{
			// TODO: log: BUTTON IGNORED (CO2 ALARM)
		}


		break;
	case APP_EMERGENCY_SILENCED:
				// TODO: log: BUTTON IGNORED (CO2 ALARM)
			break;

	default: break;
	}
}

void app_set_emergency(uint8_t on, uint32_t now)
{
	if (on)
	{
		if (app_state == APP_NORMAL)
		{
			buzzer_start(BUZZER_MODE_EMERGENCY, now);
			leds_set_emergency(1);
			app_state = APP_EMERGENCY;
		}
	}
	else
	{
		if (app_state != APP_NORMAL)
		{
			buzzer_stop();
			leds_set_emergency(0);
			app_state = APP_NORMAL;
		}
	}
}
