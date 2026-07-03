#ifndef NCE_FW_TFLN_SERDES_H
#define NCE_FW_TFLN_SERDES_H

#include <stdint.h>

#include "nce_fw/nce_fw_api.h"

enum nce_optical_lane_state {
    NCE_OPTICAL_LINK_DOWN = 0,
    NCE_OPTICAL_LINK_TRAINING = 1,
    NCE_OPTICAL_LINK_IDLE = 2,
    NCE_OPTICAL_LINK_ACTIVE = 3,
    NCE_OPTICAL_LINK_DEGRADED = 4,
    NCE_OPTICAL_LINK_FAULT = 5
};

struct nce_optical_lane_status {
    enum nce_optical_lane_state state;
    uint64_t ber_accum;
    uint32_t fault_bits;
    uint8_t locked;
};

void nce_optics_reset_all(void);
int nce_optics_init_all(void);
int nce_optics_shutdown_all(void);
int nce_optics_set_lane_active(uint32_t lane, int active);
int nce_optics_record_ber(uint32_t lane, uint64_t ber_delta);
int nce_optics_get_lane_status(uint32_t lane, struct nce_optical_lane_status *out);
uint32_t nce_optics_get_fault_bits(void);

#endif
