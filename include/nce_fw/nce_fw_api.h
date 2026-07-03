#ifndef NCE_FW_API_H
#define NCE_FW_API_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define NCE_FW_ABI_VERSION 0x00010000u
#define NCE_FW_VERSION 0x00000100u

#define NCE_FW_HBM_STACKS 4u
#define NCE_FW_OPTICAL_LANES 16u
#define NCE_FW_QUEUES 8u

#define NCE_FW_CAP_POWER_STATES (1u << 0)
#define NCE_FW_CAP_HBM4 (1u << 1)
#define NCE_FW_CAP_TFLN_OPTICS (1u << 2)
#define NCE_FW_CAP_COMPUTE_QUEUES (1u << 3)
#define NCE_FW_CAP_FW_UPDATE_AB (1u << 4)

#define NCE_FW_FAULT_POWER (1u << 0)
#define NCE_FW_FAULT_THERMAL (1u << 1)
#define NCE_FW_FAULT_HBM (1u << 2)
#define NCE_FW_FAULT_OPTICAL (1u << 3)
#define NCE_FW_FAULT_COMPUTE (1u << 4)
#define NCE_FW_FAULT_WATCHDOG (1u << 5)
#define NCE_FW_FAULT_UPDATE (1u << 6)
#define NCE_FW_FAULT_HOST_REQUEST (1u << 31)

enum nce_fw_status {
    NCE_FW_OK = 0,
    NCE_FW_ERR_INVAL = -1,
    NCE_FW_ERR_STATE = -2,
    NCE_FW_ERR_FAULT = -3,
    NCE_FW_ERR_BUSY = -4,
    NCE_FW_ERR_UNSUPPORTED = -5,
    NCE_FW_ERR_VERIFY = -6
};

enum nce_power_state {
    NCE_POWER_OFF = 0,
    NCE_POWER_STANDBY = 1,
    NCE_POWER_ACTIVE = 2,
    NCE_POWER_TURBO = 3,
    NCE_POWER_FAULT = 4
};

struct nce_fw_caps {
    uint32_t abi_version;
    uint32_t fw_version;
    uint32_t hbm_stacks;
    uint32_t optical_lanes;
    uint32_t queues;
    uint32_t capabilities;
};

struct nce_work_desc {
    uint32_t opcode;
    uint64_t src_addr;
    uint64_t dst_addr;
    uint64_t length;
    uint32_t qos_class;
    uint32_t flags;
    uint64_t completion_addr;
};

struct nce_fw_telemetry {
    uint32_t abi_version;
    uint32_t fw_version;
    uint32_t power_state;
    uint32_t fault_bits;
    uint32_t temperature_mc;
    uint32_t power_mw;
    uint64_t hbm_corrected_errors[NCE_FW_HBM_STACKS];
    uint64_t hbm_uncorrected_errors[NCE_FW_HBM_STACKS];
    uint64_t optical_ber_accum[NCE_FW_OPTICAL_LANES];
    uint32_t optical_lane_state[NCE_FW_OPTICAL_LANES];
    uint32_t queue_depth[NCE_FW_QUEUES];
    uint32_t watchdog_events;
};

int nce_fw_init(void);
int nce_fw_set_power_state(enum nce_power_state target);
enum nce_power_state nce_fw_get_power_state(void);
int nce_fw_get_telemetry(struct nce_fw_telemetry *out);
int nce_fw_submit_queue_desc(const struct nce_work_desc *desc);
int nce_fw_ack_fault(uint32_t fault_mask);
int nce_fw_get_capabilities(struct nce_fw_caps *out);

#ifdef __cplusplus
}
#endif

#endif
