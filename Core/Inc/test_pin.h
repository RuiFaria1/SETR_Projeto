/**
 * @file    test_pin.h
 * @brief   Test pin (TP) used for latency measurements with a logic analyser
 *          (section 6 of the brief). TP1 = PD15 (blue LED4 on the Discovery,
 *          also available on the header), already configured as output.
 */
#ifndef TEST_PIN_H
#define TEST_PIN_H

#include "main.h"

#define TP1_HIGH()    (LED4_GPIO_Port->BSRR = LED4_Pin)
#define TP1_LOW()     (LED4_GPIO_Port->BSRR = (uint32_t)LED4_Pin << 16)

#endif /* TEST_PIN_H */
