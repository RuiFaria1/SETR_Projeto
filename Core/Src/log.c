/**
 * @file    log.c
 * @brief   Non-blocking event log over USB CDC.
 *
 * log_event() formats "[<ms>] <CAT> <msg>\r\n" into a RAM ring buffer and
 * returns immediately. If the line does not fit it is dropped and counted
 * (reported by STATUS). log_flush(), called from the main loop, hands one
 * chunk at a time to CDC_Transmit_FS() only when the previous USB transfer
 * has finished, so nothing ever waits on the USB.
 *
 * Call log_event() from the main loop only (not from ISRs): ISRs just set
 * flags, so the buffer needs no locking.
 *
 * Until the USB CDC middleware is added to the project (usbd_cdc_if.h), the
 * lines stay in the buffer and are simply never sent.
 */
#include "log.h"
#include "main.h"
#include <stdarg.h>
#include <stdio.h>
#include <string.h>

#if defined(__has_include)
#  if __has_include("usbd_cdc_if.h")
#    include "usbd_cdc_if.h"
#    define LOG_HAVE_USB 1
#  endif
#endif

#define LOG_RING_SIZE   2048u   /* power of two */
#define LOG_LINE_MAX    96u
#define LOG_TX_CHUNK    64u     /* one Full-Speed CDC packet */

static char     s_ring[LOG_RING_SIZE];
static uint32_t s_head;         /* write index (free-running) */
static uint32_t s_tail;         /* read index  (free-running) */
static uint32_t s_dropped;

#ifdef LOG_HAVE_USB
extern USBD_HandleTypeDef hUsbDeviceFS;
static uint8_t s_tx[LOG_TX_CHUNK];   /* must stay untouched while USB sends it */
#endif

void log_event(const char *category, const char *fmt, ...)
{
    char line[LOG_LINE_MAX];
    int  n = snprintf(line, sizeof line, "[%6lu] %s ",
                      (unsigned long)HAL_GetTick(), category);
    if (n < 0) {
        return;
    }

    va_list args;
    va_start(args, fmt);
    int m = vsnprintf(line + n, sizeof line - (size_t)n, fmt, args);
    va_end(args);
    if (m < 0) {
        return;
    }

    size_t len = strnlen(line, sizeof line - 3u);   /* truncate long lines */
    line[len++] = '\r';
    line[len++] = '\n';

    if (LOG_RING_SIZE - (s_head - s_tail) < len) {
        s_dropped++;                                 /* never block */
        return;
    }
    for (size_t i = 0; i < len; i++) {
        s_ring[(s_head + i) & (LOG_RING_SIZE - 1u)] = line[i];
    }
    s_head += len;
}

void log_flush(void)
{
#ifdef LOG_HAVE_USB
    USBD_CDC_HandleTypeDef *cdc = (USBD_CDC_HandleTypeDef *)hUsbDeviceFS.pClassData;
    if (cdc == NULL || cdc->TxState != 0u) {
        return;                     /* not enumerated yet, or still sending */
    }
    uint32_t pending = s_head - s_tail;
    if (pending == 0u) {
        return;
    }
    uint32_t n = (pending > LOG_TX_CHUNK) ? LOG_TX_CHUNK : pending;
    for (uint32_t i = 0; i < n; i++) {
        s_tx[i] = (uint8_t)s_ring[(s_tail + i) & (LOG_RING_SIZE - 1u)];
    }
    if (CDC_Transmit_FS(s_tx, (uint16_t)n) == USBD_OK) {
        s_tail += n;
    }
#endif
}

uint32_t log_dropped_count(void)
{
    return s_dropped;
}
