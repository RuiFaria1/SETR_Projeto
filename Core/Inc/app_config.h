/**
 * @file    app_config.h
 * @brief   Central place for every tunable parameter of V1 (Bare Metal).
 *
 * All times are in milliseconds of the 1 ms SysTick (HAL_GetTick()).
 * Values follow the reference values of the assignment brief (R1-R3).
 */
#ifndef APP_CONFIG_H
#define APP_CONFIG_H

/* ---------------- R1: button ---------------- */
#define BTN_DEBOUNCE_MS        30u    /* 20-50 ms allowed; 30 ms covers typical tactile switch bounce (<10 ms) with margin */
#define BTN_CLICK_WINDOW_MS    400u   /* max gap between release and next press */
#define BTN_LONG_PRESS_MS      1000u  /* hold time that turns a press into a long press */

/* ---------------- R2: buzzer ---------------- */
#define BUZ_A_ON_MS            500u
#define BUZ_A_OFF_MS           500u
#define BUZ_B_ON_MS            150u
#define BUZ_B_OFF_MS           150u
#define BUZ_B_CYCLES           10u    /* 10 x 300 ms = 3 s, then stops by itself */
#define BUZ_EMERG_ON_MS        100u
#define BUZ_EMERG_OFF_MS       100u

#define BUZ_A_FREQ_INIT_HZ     2000u
#define BUZ_A_FREQ_MIN_HZ      500u
#define BUZ_A_FREQ_MAX_HZ      4000u
#define BUZ_A_FREQ_STEP_HZ     250u
#define BUZ_B_FREQ_HZ          2000u  /* not fixed by the brief */
#define BUZ_EMERG_FREQ_HZ      3000u

/* ---------------- R3: LEDs ---------------- */
#define LED2_BLINK_HALF_MS     100u   /* 5 Hz: 100 ms on / 100 ms off */
#define LED2_BURST_MS          1000u  /* burst length */
#define LED2_BURST_PERIOD_MS   3000u  /* a new burst every 3 s of continuous activity */

#endif /* APP_CONFIG_H */
