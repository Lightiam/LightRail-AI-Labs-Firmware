#include "telemetry.h"

#include "compute/nce_queues.h"
#include "compute/watchdog.h"
#include "hbm/hbm_init.h"
#include "optics/tfln_serdes.h"
#include "power/power_domains.h"

uint32_t nce_telemetry_fault_bits(void)
{
    return nce_power_get_fault_bits() |
           nce_hbm_get_fault_bits() |
           nce_optics_get_fault_bits() |
           nce_compute_get_fault_bits();
}

int nce_telemetry_snapshot(struct nce_fw_telemetry *out)
{
    uint32_t i;

    if (out == 0) {
        return NCE_FW_ERR_INVAL;
    }

    out->abi_version = NCE_FW_ABI_VERSION;
    out->fw_version = NCE_FW_VERSION;
    out->power_state = (uint32_t)nce_power_get_state();
    out->fault_bits = nce_telemetry_fault_bits();
    out->temperature_mc = nce_power_get_temperature_mc();
    out->power_mw = nce_power_get_power_mw();
    for (i = 0u; i < NCE_FW_HBM_STACKS; ++i) {
        struct nce_hbm_stack_status hbm;
        if (nce_hbm_get_status(i, &hbm) == NCE_FW_OK) {
            out->hbm_corrected_errors[i] = hbm.corrected_errors;
            out->hbm_uncorrected_errors[i] = hbm.uncorrected_errors;
        } else {
            out->hbm_corrected_errors[i] = 0u;
            out->hbm_uncorrected_errors[i] = 0u;
        }
    }
    for (i = 0u; i < NCE_FW_OPTICAL_LANES; ++i) {
        struct nce_optical_lane_status lane;
        if (nce_optics_get_lane_status(i, &lane) == NCE_FW_OK) {
            out->optical_ber_accum[i] = lane.ber_accum;
            out->optical_lane_state[i] = (uint32_t)lane.state;
        } else {
            out->optical_ber_accum[i] = 0u;
            out->optical_lane_state[i] = 0u;
        }
    }
    for (i = 0u; i < NCE_FW_QUEUES; ++i) {
        out->queue_depth[i] = nce_compute_queue_depth(i);
    }
    out->watchdog_events = nce_watchdog_events();

    return NCE_FW_OK;
}
