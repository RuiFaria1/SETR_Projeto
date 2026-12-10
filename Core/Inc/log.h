/**
 * @file    log.h
 * @brief   Event log interface (R4).
 *
 * Lines have the format "[<ms>] <CATEGORY> <message>".
 * Non-blocking: lines go to a ring buffer, log_flush() sends them over USB
 * CDC when the USB is free. Lines that do not fit are dropped and counted.
 */
#ifndef LOG_H
#define LOG_H

#include <stdint.h>

/* Categories required by the brief */
#define LOG_BTN  "BTN"
#define LOG_BUZ  "BUZ"
#define LOG_LED  "LED"
#define LOG_CO2  "CO2"
#define LOG_CMD  "CMD"
#define LOG_ERR  "ERR"

/**
 * Queue one log line. Must never block: if it does not fit it is dropped
 * and counted.
 */
void log_event(const char *category, const char *fmt, ...)
    __attribute__((format(printf, 2, 3)));

/** Call every main-loop iteration: sends pending log data over USB CDC. */
void log_flush(void);

/** Number of log lines dropped because the buffer was full. */
uint32_t log_dropped_count(void);

#endif /* LOG_H */
