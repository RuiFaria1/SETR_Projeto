/**
 * @file    buzzer.c
 * @brief   R2 - buzzer patterns (Mode A, Mode B, CO2 emergency).
 *
 * Hardware: TIM3 channel 1, PC6 (AF2), PWM mode 1, 50 % duty.
 * TIM3 runs at 1 MHz (prescaler), so ARR = 1e6 / f - 1:
 *   500 Hz -> 1999, 4000 Hz -> 249 (plenty of resolution).
 * The timer is configured here directly with registers instead of through
 * CubeMX, so regenerating the project does not remove it.
 *
 * Pattern state machine per mode:  ON --(on_ms)--> OFF --(off_ms)--> ON ...
 * Mode B counts cycles and goes to IDLE after BUZ_B_CYCLES.
 */
#include "buzzer.h"
#include "app_config.h"
#include "log.h"
#include "test_pin.h"
#include "main.h"

#define PWM_TICK_HZ  1000000u

typedef struct {
    buz_mode_t mode;
    bool       phase_on;
    uint32_t   next_edge;      /* deadline of the current phase */
    uint32_t   activation;     /* when the current mode started */
    uint16_t   on_ms;
    uint16_t   off_ms;
    uint8_t    cycles_left;    /* Mode B only */
    uint32_t   tone_hz;        /* tone of the current "on" phase */
    uint32_t   freq_a_hz;      /* configured Mode A tone (FREQ+/-) */
    bool       muted;
} buzzer_t;

static buzzer_t s_buz;

/* ---------------- low level PWM ---------------- */

static uint32_t tim3_clock_hz(void)
{
    /* APB1 timers run at 2 x PCLK1 when the APB1 prescaler is not 1 */
    uint32_t pclk1 = HAL_RCC_GetPCLK1Freq();
    return ((RCC->CFGR & RCC_CFGR_PPRE1) == RCC_CFGR_PPRE1_DIV1) ? pclk1 : 2u * pclk1;
}

static void pwm_init(void)
{
    __HAL_RCC_GPIOC_CLK_ENABLE();
    __HAL_RCC_TIM3_CLK_ENABLE();

    GPIO_InitTypeDef gpio = {0};
    gpio.Pin       = GPIO_PIN_6;
    gpio.Mode      = GPIO_MODE_AF_PP;
    gpio.Pull      = GPIO_NOPULL;
    gpio.Speed     = GPIO_SPEED_FREQ_LOW;
    gpio.Alternate = GPIO_AF2_TIM3;
    HAL_GPIO_Init(GPIOC, &gpio);

    TIM3->CR1   = 0;
    TIM3->PSC   = (tim3_clock_hz() / PWM_TICK_HZ) - 1u;
    TIM3->ARR   = (PWM_TICK_HZ / BUZ_A_FREQ_INIT_HZ) - 1u;
    TIM3->CCR1  = 0;                                       /* silent */
    TIM3->CCMR1 = (6u << TIM_CCMR1_OC1M_Pos) | TIM_CCMR1_OC1PE;   /* PWM mode 1 */
    TIM3->CCER  = TIM_CCER_CC1E;
    TIM3->CR1   = TIM_CR1_ARPE;
    TIM3->EGR   = TIM_EGR_UG;                              /* load PSC/ARR */
    TIM3->CR1  |= TIM_CR1_CEN;
}

static void pwm_tone(uint32_t hz)
{
    uint32_t arr = (PWM_TICK_HZ / hz) - 1u;
    TIM3->ARR  = arr;
    TIM3->CCR1 = (arr + 1u) / 2u;
    TIM3->EGR  = TIM_EGR_UG;      /* apply now, restart the period */
    TP1_LOW();                    /* latency measurement end (sound starts) */
}

static void pwm_silence(void)
{
    TIM3->CCR1 = 0;               /* output stays low */
}

static void apply_output(void)
{
    if (s_buz.mode != BUZ_MODE_IDLE && s_buz.phase_on && !s_buz.muted) {
        pwm_tone(s_buz.tone_hz);
    } else {
        pwm_silence();
    }
}

/* ---------------- pattern logic ---------------- */

static uint32_t mode_tone(buz_mode_t mode)
{
    switch (mode) {
    case BUZ_MODE_A:         return s_buz.freq_a_hz;
    case BUZ_MODE_B:         return BUZ_B_FREQ_HZ;
    case BUZ_MODE_EMERGENCY: return BUZ_EMERG_FREQ_HZ;
    default:                 return BUZ_A_FREQ_INIT_HZ;
    }
}

void buzzer_init(void)
{
    s_buz.mode      = BUZ_MODE_IDLE;
    s_buz.phase_on  = false;
    s_buz.freq_a_hz = BUZ_A_FREQ_INIT_HZ;
    s_buz.muted     = false;
    pwm_init();
}

void buzzer_start(buz_mode_t mode, uint32_t now)
{
    if (mode == BUZ_MODE_IDLE) {
        buzzer_stop();
        return;
    }

    switch (mode) {
    case BUZ_MODE_A:
        s_buz.on_ms = BUZ_A_ON_MS;     s_buz.off_ms = BUZ_A_OFF_MS;     break;
    case BUZ_MODE_B:
        s_buz.on_ms = BUZ_B_ON_MS;     s_buz.off_ms = BUZ_B_OFF_MS;
        s_buz.cycles_left = BUZ_B_CYCLES;                               break;
    default:
        s_buz.on_ms = BUZ_EMERG_ON_MS; s_buz.off_ms = BUZ_EMERG_OFF_MS; break;
    }

    s_buz.mode       = mode;
    s_buz.phase_on   = true;
    s_buz.activation = now;
    s_buz.next_edge  = now + s_buz.on_ms;
    s_buz.tone_hz    = mode_tone(mode);
    apply_output();
    log_event(LOG_BUZ, "%s START %luHz%s", buzzer_mode_name(mode),
              (unsigned long)s_buz.tone_hz, s_buz.muted ? " (MUTED)" : "");
}

void buzzer_stop(void)
{
    if (s_buz.mode != BUZ_MODE_IDLE) {
        log_event(LOG_BUZ, "%s STOP", buzzer_mode_name(s_buz.mode));
    }
    s_buz.mode     = BUZ_MODE_IDLE;
    s_buz.phase_on = false;
    apply_output();
}

void buzzer_update(uint32_t now)
{
    /* "while" so that, if the loop was ever late, we catch up deadlines
     * instead of shifting the whole pattern (no accumulated drift). */
    while (s_buz.mode != BUZ_MODE_IDLE && (int32_t)(now - s_buz.next_edge) >= 0) {
        if (s_buz.phase_on) {
            /* ON -> OFF */
            s_buz.phase_on   = false;
            s_buz.next_edge += s_buz.off_ms;
        } else {
            /* OFF -> ON: end of a full cycle */
            if (s_buz.mode == BUZ_MODE_B && --s_buz.cycles_left == 0u) {
                /* 10 full cycles = exactly 3 s */
                log_event(LOG_BUZ, "MODE_B DONE");
                s_buz.mode     = BUZ_MODE_IDLE;
                s_buz.phase_on = false;
                apply_output();
                break;
            }
            /* New cycle: pick up any FREQ+/- change */
            s_buz.phase_on   = true;
            s_buz.next_edge += s_buz.on_ms;
            s_buz.tone_hz    = mode_tone(s_buz.mode);
        }
        apply_output();
    }
}

void buzzer_set_mute(bool mute)
{
    s_buz.muted = mute;
    apply_output();
}

bool buzzer_is_muted(void)
{
    return s_buz.muted;
}

bool buzzer_freq_step(int step)
{
    int32_t f = (int32_t)s_buz.freq_a_hz + step * (int32_t)BUZ_A_FREQ_STEP_HZ;
    if (f < (int32_t)BUZ_A_FREQ_MIN_HZ || f > (int32_t)BUZ_A_FREQ_MAX_HZ) {
        return false;
    }
    s_buz.freq_a_hz = (uint32_t)f;    /* used at the next "on" phase */
    log_event(LOG_BUZ, "FREQ %luHz", (unsigned long)s_buz.freq_a_hz);
    return true;
}

uint32_t buzzer_get_freq_a(void)        { return s_buz.freq_a_hz; }
buz_mode_t buzzer_get_mode(void)        { return s_buz.mode; }
bool buzzer_phase_on(void)              { return s_buz.mode != BUZ_MODE_IDLE && s_buz.phase_on; }
uint32_t buzzer_activation_tick(void)   { return s_buz.activation; }

const char *buzzer_mode_name(buz_mode_t mode)
{
    switch (mode) {
    case BUZ_MODE_A:         return "MODE_A";
    case BUZ_MODE_B:         return "MODE_B";
    case BUZ_MODE_EMERGENCY: return "EMERGENCY";
    default:                 return "IDLE";
    }
}
