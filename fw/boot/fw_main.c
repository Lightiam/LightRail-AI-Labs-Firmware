#include "nce_fw/nce_fw_api.h"

#include "compute/nce_queues.h"
#include "hbm/hbm_init.h"
#include "hal/csr.h"
#include "optics/tfln_serdes.h"
#include "power/dvfs_state_machine.h"
#include "power/power_domains.h"
#include "telemetry/telemetry.h"
#include "update/fw_update.h"

static uint8_t g_initialized;

static int latch_fault(uint32_t fault_bits)
{
    (void)nce_compute_disable_queues();
    (void)nce_dvfs_apply_power_state(NCE_POWER_FAULT);
    return nce_power_enter_fault(fault_bits);
}

static int enter_active_sequence(void)
{
    int rc;

    rc = nce_power_enter_active();
    if (rc != NCE_FW_OK) {
        return rc;
    }

    rc = nce_hbm_init_all();
    if (rc != NCE_FW_OK) {
        return latch_fault(NCE_FW_FAULT_HBM);
    }

    rc = nce_optics_init_all();
    if (rc != NCE_FW_OK) {
        return latch_fault(NCE_FW_FAULT_OPTICAL);
    }

    rc = nce_compute_enable_queues();
    if (rc != NCE_FW_OK) {
        return latch_fault(NCE_FW_FAULT_COMPUTE);
    }

    (void)nce_dvfs_apply_power_state(NCE_POWER_ACTIVE);
    return NCE_FW_OK;
}

int nce_fw_init(void)
{
    nce_csr_disable_interrupts();
    nce_power_reset_model();
    nce_dvfs_reset();
    nce_hbm_reset_all();
    nce_optics_reset_all();
    nce_compute_reset();
    nce_fw_update_reset();
    g_initialized = 1u;
    return nce_fw_set_power_state(NCE_POWER_STANDBY);
}

int nce_fw_set_power_state(enum nce_power_state target)
{
    int rc;
    uint32_t faults;

    if (g_initialized == 0u) {
        nce_power_reset_model();
        nce_dvfs_reset();
        nce_hbm_reset_all();
        nce_optics_reset_all();
        nce_compute_reset();
        nce_fw_update_reset();
        g_initialized = 1u;
    }

    faults = nce_compute_poll_watchdogs();
    faults |= nce_telemetry_fault_bits();
    if ((target != NCE_POWER_FAULT) &&
        (faults != 0u) &&
        (nce_power_get_state() != NCE_POWER_FAULT)) {
        return latch_fault(faults);
    }

    switch (target) {
    case NCE_POWER_OFF:
        rc = nce_compute_disable_queues();
        if (rc != NCE_FW_OK) {
            return rc;
        }
        (void)nce_optics_shutdown_all();
        (void)nce_hbm_shutdown_all();
        rc = nce_power_enter_off();
        (void)nce_dvfs_apply_power_state(nce_power_get_state());
        return rc;
    case NCE_POWER_STANDBY:
        rc = nce_compute_disable_queues();
        if (rc != NCE_FW_OK) {
            return rc;
        }
        (void)nce_optics_shutdown_all();
        (void)nce_hbm_shutdown_all();
        rc = nce_power_enter_standby();
        (void)nce_dvfs_apply_power_state(nce_power_get_state());
        return rc;
    case NCE_POWER_ACTIVE:
        if (nce_power_get_state() == NCE_POWER_TURBO) {
            rc = nce_power_enter_active();
            (void)nce_dvfs_apply_power_state(nce_power_get_state());
            return rc;
        }
        return enter_active_sequence();
    case NCE_POWER_TURBO:
        if ((nce_power_get_state() == NCE_POWER_OFF) ||
            (nce_power_get_state() == NCE_POWER_STANDBY)) {
            rc = enter_active_sequence();
            if (rc != NCE_FW_OK) {
                return rc;
            }
        }
        rc = nce_power_enter_turbo();
        (void)nce_dvfs_apply_power_state(nce_power_get_state());
        return rc;
    case NCE_POWER_FAULT:
        return latch_fault(NCE_FW_FAULT_HOST_REQUEST);
    default:
        return NCE_FW_ERR_INVAL;
    }
}

enum nce_power_state nce_fw_get_power_state(void)
{
    return nce_power_get_state();
}

int nce_fw_get_telemetry(struct nce_fw_telemetry *out)
{
    uint32_t faults = nce_compute_poll_watchdogs();

    faults |= nce_telemetry_fault_bits();
    if ((faults != 0u) && (nce_power_get_state() != NCE_POWER_FAULT)) {
        (void)latch_fault(faults);
    }

    return nce_telemetry_snapshot(out);
}

int nce_fw_submit_queue_desc(const struct nce_work_desc *desc)
{
    enum nce_power_state state = nce_power_get_state();

    if ((state == NCE_POWER_FAULT) || (nce_telemetry_fault_bits() != 0u)) {
        return NCE_FW_ERR_FAULT;
    }
    if ((state != NCE_POWER_ACTIVE) && (state != NCE_POWER_TURBO)) {
        return NCE_FW_ERR_STATE;
    }

    return nce_compute_submit(desc);
}

int nce_fw_ack_fault(uint32_t fault_mask)
{
    int rc;

    if (fault_mask == 0u) {
        return NCE_FW_ERR_INVAL;
    }

    nce_hbm_reset_all();
    nce_optics_reset_all();
    nce_compute_reset();
    rc = nce_power_clear_faults(fault_mask);
    if (rc == NCE_FW_OK) {
        (void)nce_dvfs_apply_power_state(nce_power_get_state());
    }

    return rc;
}

int nce_fw_get_capabilities(struct nce_fw_caps *out)
{
    if (out == 0) {
        return NCE_FW_ERR_INVAL;
    }

    out->abi_version = NCE_FW_ABI_VERSION;
    out->fw_version = NCE_FW_VERSION;
    out->hbm_stacks = NCE_FW_HBM_STACKS;
    out->optical_lanes = NCE_FW_OPTICAL_LANES;
    out->queues = NCE_FW_QUEUES;
    out->capabilities = NCE_FW_CAP_POWER_STATES |
                        NCE_FW_CAP_HBM4 |
                        NCE_FW_CAP_TFLN_OPTICS |
                        NCE_FW_CAP_COMPUTE_QUEUES |
                        NCE_FW_CAP_FW_UPDATE_AB;
    return NCE_FW_OK;
}

void nce_fw_reset_entry(void)
{
    (void)nce_fw_init();
    for (;;) {
        nce_csr_wait_for_interrupt();
    }
}
