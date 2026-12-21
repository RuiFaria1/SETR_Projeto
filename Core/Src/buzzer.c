#include "buzzer.h"
#include "main.h"

#define BUZZER_HZ 2000
#define BUZZER_A_MS 500
#define BUZZER_B_MS 150
#define BUZZER_B_CYCLES 10
#define BUZZER_EMERGENCY_HZ 3000
#define BUZZER_EMERGENCY_MS 100

// TIM3 CH1 (PC6)
extern TIM_HandleTypeDef htim3;

static buzzer_mode_t buzzer_mode = BUZZER_MODE_IDLE;  // Current mode
static uint8_t  buzzer_phase_on = 0;      // 1 = sound on, 0 = sound off
static uint32_t buzzer_next_edge = 0;     // Time of the next on/off switch
static uint32_t buzzer_ms = 0;            // Time of the current mode
static uint32_t buzzer_tone_hz = 0;       // Tone of the current mode
static uint8_t  buzzer_cycles_left = 0;   // Cycles left in Mode B
static uint32_t buzzer_freq_a = 2000;     // Mode A tone, read at the start of every beep


//Returns how many times per second TIM3's counter goes up by 1
static uint32_t buzzer_timer_tick_hz(void)
{
    uint32_t tim_clk = HAL_RCC_GetPCLK1Freq();

    // APB1 timers run at 2x PCLK1 when the APB1 prescaler is not 1
    if ((RCC->CFGR & RCC_CFGR_PPRE1) != RCC_CFGR_PPRE1_DIV1)
        tim_clk *= 2;

    // The prescaler divides the timer clock by (PSC + 1)
    return tim_clk / (htim3.Instance->PSC + 1);
}


// Starts the PWM with CCR = 0
void buzzer_init(void)
{
	// Start in silence
    __HAL_TIM_SET_COMPARE(&htim3, TIM_CHANNEL_1, 0);
    HAL_TIM_PWM_Start(&htim3, TIM_CHANNEL_1);
}


// When it is time (now >= buzzer_next_edge), switches ON -> OFF or OFF -> ON
void buzzer_update(uint32_t now)
{
    // Does nothing when no mode is active
    if (buzzer_mode == BUZZER_MODE_IDLE)
        return;

    // Signed difference so the check still works when HAL_GetTick() wraps
    if ((int32_t)(now - buzzer_next_edge) < 0)
        return;

    if (buzzer_phase_on)
    {
        // ON -> OFF
        buzzer_phase_on = 0;
        buzzer_silence();
    }
    else
    {
        // OFF -> ON: one full beep on and off has ended
        // Mode B: Stops after 10 cycles
        if (buzzer_mode == BUZZER_MODE_B)
        {
            buzzer_cycles_left--;
            if (buzzer_cycles_left == 0)
            {
                buzzer_stop();
                return;
            }
        }

        // Mode A: reads the frequency at the start of each beep, so a change applies from the next cycle
        if (buzzer_mode == BUZZER_MODE_A)
            buzzer_tone_hz = buzzer_freq_a;

        buzzer_phase_on = 1;
        buzzer_tone(buzzer_tone_hz);
    }

    // Schedule from the previous switch (not from now), so the rhythm never drifts
    buzzer_next_edge += buzzer_ms;
}


// The switch copies the chosen mode tone and timing into the variables, where then they are used by buzzer_update()
void buzzer_start(buzzer_mode_t mode, uint32_t now)
{
    switch (mode)
    {
        case BUZZER_MODE_A:
            buzzer_tone_hz = BUZZER_HZ;
            buzzer_ms = BUZZER_A_MS;
            break;

        case BUZZER_MODE_B:
            buzzer_tone_hz = BUZZER_HZ;
            buzzer_ms = BUZZER_B_MS;
            buzzer_cycles_left = BUZZER_B_CYCLES;
            break;

        case BUZZER_MODE_EMERGENCY:
            buzzer_tone_hz = BUZZER_EMERGENCY_HZ;
            buzzer_ms = BUZZER_EMERGENCY_MS;
            break;

        default:
            buzzer_stop();
            return;
    }

    // Start in the ON phase: tone now, first switch after buzzer_ms
    buzzer_mode = mode;
    buzzer_phase_on = 1;
    buzzer_next_edge = now + buzzer_ms;
    buzzer_tone(buzzer_tone_hz);
}


// Stops the buzzer and goes back to IDLE
void buzzer_stop(void)
{
    buzzer_mode = BUZZER_MODE_IDLE;
    buzzer_silence();
}


// Plays a tone of Hz by setting the timer period and a 50% duty cycle.
void buzzer_tone(uint32_t hz)
{
	// timer ticks per period
    uint32_t period = buzzer_timer_tick_hz() / hz;

    // frequency limits
    if (period < 2)
        period = 2;
    if (period > 65536)
        period = 65536;

    __HAL_TIM_SET_AUTORELOAD(&htim3, period - 1);
    __HAL_TIM_SET_COMPARE(&htim3, TIM_CHANNEL_1, period / 2);
    __HAL_TIM_SET_COUNTER(&htim3, 0);   // avoid counting past a smaller ARR
}

// Stops the buzzer
void buzzer_silence(void)
{
    __HAL_TIM_SET_COMPARE(&htim3, TIM_CHANNEL_1, 0);
}

// 1 while a beep is on, 0 when its off or when stopped.
// Used so LED1 blinks together with the beeps.
uint8_t buzzer_is_on_phase(void)
{
    return (buzzer_mode != BUZZER_MODE_IDLE) && buzzer_phase_on;
}

// 1 while any mode is running (on or off phase), 0 when stopped.
// Used for the LED2 bursts.
uint8_t buzzer_is_active(void)
{
    return buzzer_mode != BUZZER_MODE_IDLE;
}
