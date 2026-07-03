#ifndef NCE_FW_HBM_INIT_H
#define NCE_FW_HBM_INIT_H

#include <stdint.h>

#include "nce_fw/nce_fw_api.h"

enum nce_hbm_state {
    NCE_HBM_RESET = 0,
    NCE_HBM_CLOCKED = 1,
    NCE_HBM_TRAINING = 2,
    NCE_HBM_READY = 3,
    NCE_HBM_DEGRADED = 4,
    NCE_HBM_FAILED = 5
};

struct nce_hbm_stack_status {
    enum nce_hbm_state state;
    uint32_t fault_bits;
    uint64_t corrected_errors;
    uint64_t uncorrected_errors;
};

void nce_hbm_reset_all(void);
int nce_hbm_init_all(void);
int nce_hbm_shutdown_all(void);
int nce_hbm_scrub_stack(uint32_t stack);
int nce_hbm_get_status(uint32_t stack, struct nce_hbm_stack_status *out);
uint32_t nce_hbm_get_fault_bits(void);

#endif
