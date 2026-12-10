#ifndef BUZZER_H
#define BUZZER_H

#include <stdint.h>

void buzzer_init(void);
void buzzer_update(uint32_t now);

#endif /* BUZZER_H */
