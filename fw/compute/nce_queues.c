#include "nce_queues.h"

#include "optics/tfln_inline_asm.h"
#include "power/power_domains.h"
#include "watchdog.h"

struct nce_queue_state {
    uint8_t enabled;
    uint32_t depth;
    uint32_t fault_bits;
};

static struct nce_queue_state g_queues[NCE_FW_QUEUES];

static int valid_queue(uint32_t queue)
{
    return queue < NCE_FW_QUEUES;
}

static uint32_t desc_queue(const struct nce_work_desc *desc)
{
    return desc->qos_class % NCE_FW_QUEUES;
}

static int validate_desc(const struct nce_work_desc *desc)
{
    if (desc == 0) {
        return NCE_FW_ERR_INVAL;
    }
    if (desc->length == 0u) {
        return NCE_FW_ERR_INVAL;
    }
    if ((desc->src_addr == 0u) || (desc->dst_addr == 0u)) {
        return NCE_FW_ERR_INVAL;
    }
    if ((desc->completion_addr & 0x7u) != 0u) {
        return NCE_FW_ERR_INVAL;
    }

    return NCE_FW_OK;
}

void nce_compute_reset(void)
{
    uint32_t i;

    for (i = 0u; i < NCE_FW_QUEUES; ++i) {
        g_queues[i].enabled = 0u;
        g_queues[i].depth = 0u;
        g_queues[i].fault_bits = 0u;
    }
    nce_watchdog_reset();
}

int nce_compute_enable_queues(void)
{
    uint32_t i;

    if (!nce_power_domain_is_on(NCE_DOMAIN_CORE_LOGIC)) {
        return NCE_FW_ERR_STATE;
    }

    for (i = 0u; i < NCE_FW_QUEUES; ++i) {
        g_queues[i].enabled = 1u;
        g_queues[i].fault_bits = 0u;
    }
    return NCE_FW_OK;
}

int nce_compute_disable_queues(void)
{
    uint32_t i;

    for (i = 0u; i < NCE_FW_QUEUES; ++i) {
        g_queues[i].enabled = 0u;
        g_queues[i].depth = 0u;
    }
    return NCE_FW_OK;
}

int nce_compute_submit(const struct nce_work_desc *desc)
{
    uint32_t queue;
    int rc = validate_desc(desc);

    if (rc != NCE_FW_OK) {
        return rc;
    }

    queue = desc_queue(desc);
    if (!valid_queue(queue) || (g_queues[queue].enabled == 0u)) {
        return NCE_FW_ERR_STATE;
    }
    if (g_queues[queue].depth >= NCE_QUEUE_MAX_DEPTH) {
        return NCE_FW_ERR_BUSY;
    }

    ++g_queues[queue].depth;
    nce_watchdog_mark_submit(queue);
    nce_tfln_doorbell_fence();
    return NCE_FW_OK;
}

int nce_compute_complete(uint32_t queue)
{
    if (!valid_queue(queue)) {
        return NCE_FW_ERR_INVAL;
    }
    if (g_queues[queue].depth == 0u) {
        return NCE_FW_ERR_STATE;
    }

    --g_queues[queue].depth;
    if (g_queues[queue].depth == 0u) {
        nce_watchdog_mark_complete(queue);
    }
    return NCE_FW_OK;
}

uint32_t nce_compute_queue_depth(uint32_t queue)
{
    if (!valid_queue(queue)) {
        return 0u;
    }

    return g_queues[queue].depth;
}

uint32_t nce_compute_get_fault_bits(void)
{
    uint32_t i;
    uint32_t faults = 0u;

    for (i = 0u; i < NCE_FW_QUEUES; ++i) {
        faults |= g_queues[i].fault_bits;
    }

    return faults;
}

uint32_t nce_compute_poll_watchdogs(void)
{
    uint32_t faults = nce_watchdog_poll();
    uint32_t i;

    if (faults != 0u) {
        for (i = 0u; i < NCE_FW_QUEUES; ++i) {
            if (g_queues[i].depth != 0u) {
                g_queues[i].fault_bits |= NCE_FW_FAULT_WATCHDOG |
                                           NCE_FW_FAULT_COMPUTE;
                g_queues[i].depth = 0u;
            }
        }
    }

    return faults;
}
