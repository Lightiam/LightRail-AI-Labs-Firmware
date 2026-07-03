#ifndef NCE_FW_WATCHDOG_H
#define NCE_FW_WATCHDOG_H

#include <stdint.h>

#include "nce_fw/nce_fw_api.h"

#define NCE_WATCHDOG_TIMEOUT_TICKS 1024ull

void nce_watchdog_reset(void);
void nce_watchdog_mark_submit(uint32_t queue);
void nce_watchdog_mark_complete(uint32_t queue);
uint32_t nce_watchdog_poll(void);
uint32_t nce_watchdog_events(void);
void nce_watchdog_advance(uint64_t ticks);

#endif
