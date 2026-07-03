#ifndef NCE_FW_DVFS_STATE_MACHINE_H
#define NCE_FW_DVFS_STATE_MACHINE_H

#include <stdint.h>

#include "nce_fw/nce_fw_api.h"

enum nce_dvfs_level {
    NCE_DVFS_IDLE = 0,
    NCE_DVFS_NOMINAL = 1,
    NCE_DVFS_TURBO = 2
};

struct nce_dvfs_snapshot {
    enum nce_dvfs_level level;
    uint32_t frequency_mhz;
    uint32_t voltage_mv;
};

void nce_dvfs_reset(void);
int nce_dvfs_apply_power_state(enum nce_power_state state);
void nce_dvfs_get_snapshot(struct nce_dvfs_snapshot *out);

#endif
