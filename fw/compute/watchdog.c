#include "watchdog.h"

struct watchdog_queue_state {
    uint8_t active;
    uint64_t last_progress_tick;
};

static struct watchdog_queue_state g_watchdog[NCE_FW_QUEUES];
static uint64_t g_tick;
static uint32_t g_events;

static int valid_queue(uint32_t queue)
{
    return queue < NCE_FW_QUEUES;
}

void nce_watchdog_reset(void)
{
    uint32_t i;

    for (i = 0u; i < NCE_FW_QUEUES; ++i) {
        g_watchdog[i].active = 0u;
        g_watchdog[i].last_progress_tick = 0u;
    }
    g_tick = 0u;
    g_events = 0u;
}

void nce_watchdog_mark_submit(uint32_t queue)
{
    if (!valid_queue(queue)) {
        return;
    }

    ++g_tick;
    g_watchdog[queue].active = 1u;
    g_watchdog[queue].last_progress_tick = g_tick;
}

void nce_watchdog_mark_complete(uint32_t queue)
{
    if (!valid_queue(queue)) {
        return;
    }

    ++g_tick;
    g_watchdog[queue].active = 0u;
    g_watchdog[queue].last_progress_tick = g_tick;
}

uint32_t nce_watchdog_poll(void)
{
    uint32_t i;
    uint32_t faults = 0u;

    ++g_tick;
    for (i = 0u; i < NCE_FW_QUEUES; ++i) {
        if ((g_watchdog[i].active != 0u) &&
            ((g_tick - g_watchdog[i].last_progress_tick) >
             NCE_WATCHDOG_TIMEOUT_TICKS)) {
            faults |= NCE_FW_FAULT_WATCHDOG;
            ++g_events;
            g_watchdog[i].active = 0u;
        }
    }

    return faults;
}

uint32_t nce_watchdog_events(void)
{
    return g_events;
}

void nce_watchdog_advance(uint64_t ticks)
{
    g_tick += ticks;
}
