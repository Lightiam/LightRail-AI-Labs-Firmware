#ifndef NCE_FW_NCE_QUEUES_H
#define NCE_FW_NCE_QUEUES_H

#include <stdint.h>

#include "nce_fw/nce_fw_api.h"

#define NCE_QUEUE_MAX_DEPTH 256u
#define NCE_WORK_FLAG_TRACE (1u << 0)
#define NCE_WORK_FLAG_SYNC (1u << 1)

void nce_compute_reset(void);
int nce_compute_enable_queues(void);
int nce_compute_disable_queues(void);
int nce_compute_submit(const struct nce_work_desc *desc);
int nce_compute_complete(uint32_t queue);
uint32_t nce_compute_queue_depth(uint32_t queue);
uint32_t nce_compute_get_fault_bits(void);
uint32_t nce_compute_poll_watchdogs(void);

#endif
