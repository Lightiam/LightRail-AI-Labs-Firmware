#include "dvfs_state_machine.h"

static struct nce_dvfs_snapshot g_dvfs;

void nce_dvfs_reset(void)
{
    g_dvfs.level = NCE_DVFS_IDLE;
    g_dvfs.frequency_mhz = 250u;
    g_dvfs.voltage_mv = 650u;
}

int nce_dvfs_apply_power_state(enum nce_power_state state)
{
    switch (state) {
    case NCE_POWER_OFF:
    case NCE_POWER_STANDBY:
        g_dvfs.level = NCE_DVFS_IDLE;
        g_dvfs.frequency_mhz = 250u;
        g_dvfs.voltage_mv = 650u;
        return NCE_FW_OK;
    case NCE_POWER_ACTIVE:
        g_dvfs.level = NCE_DVFS_NOMINAL;
        g_dvfs.frequency_mhz = 1200u;
        g_dvfs.voltage_mv = 780u;
        return NCE_FW_OK;
    case NCE_POWER_TURBO:
        g_dvfs.level = NCE_DVFS_TURBO;
        g_dvfs.frequency_mhz = 1600u;
        g_dvfs.voltage_mv = 860u;
        return NCE_FW_OK;
    case NCE_POWER_FAULT:
        g_dvfs.level = NCE_DVFS_IDLE;
        g_dvfs.frequency_mhz = 250u;
        g_dvfs.voltage_mv = 650u;
        return NCE_FW_ERR_FAULT;
    default:
        return NCE_FW_ERR_INVAL;
    }
}

void nce_dvfs_get_snapshot(struct nce_dvfs_snapshot *out)
{
    if (out == 0) {
        return;
    }

    *out = g_dvfs;
}
