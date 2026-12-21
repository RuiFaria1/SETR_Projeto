#ifndef BUZZER_H
#define BUZZER_H

#include <stdint.h>

typedef enum
{
    BUZZER_MODE_IDLE = 0,
    BUZZER_MODE_A,
    BUZZER_MODE_B,
    BUZZER_MODE_EMERGENCY
} buzzer_mode_t;

void buzzer_init(void);
void buzzer_update(uint32_t now);
void buzzer_start(buzzer_mode_t mode, uint32_t now);
void buzzer_stop(void);
void buzzer_tone(uint32_t hz);
void buzzer_silence(void);
uint8_t buzzer_is_on_phase(void);
uint8_t buzzer_is_active(void);


#endif /* BUZZER_H */
