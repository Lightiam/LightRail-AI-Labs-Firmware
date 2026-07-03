#ifndef NCE_FW_POWER_DOMAINS_H
#define NCE_FW_POWER_DOMAINS_H

#include <stdint.h>

#include "nce_fw/nce_fw_api.h"

enum nce_power_domain_id {
    NCE_DOMAIN_ALWAYS_ON = 0,
    NCE_DOMAIN_MGMT_CTRL,
    NCE_DOMAIN_CORE_LOGIC,
    NCE_DOMAIN_TURBO,
    NCE_DOMAIN_HBM0,
    NCE_DOMAIN_HBM1,
    NCE_DOMAIN_HBM2,
    NCE_DOMAIN_HBM3,
    NCE_DOMAIN_OPTICS,
    NCE_DOMAIN_SERDES_TX,
    NCE_DOMAIN_SERDES_RX,
    NCE_DOMAIN_COUNT
};

enum nce_power_domain_state {
    NCE_DOMAIN_OFF = 0,
    NCE_DOMAIN_ON = 1,
    NCE_DOMAIN_FAULTED = 2
};

struct nce_power_snapshot {
    enum nce_power_state state;
    enum nce_power_domain_state domains[NCE_DOMAIN_COUNT];
    uint32_t fault_bits;
    uint32_t temperature_mc;
    uint32_t power_mw;
};

void nce_power_reset_model(void);
int nce_power_enter_off(void);
int nce_power_enter_standby(void);
int nce_power_enter_active(void);
int nce_power_enter_turbo(void);
int nce_power_enter_fault(uint32_t fault_bits);
int nce_power_clear_faults(uint32_t fault_mask);
enum nce_power_state nce_power_get_state(void);
uint32_t nce_power_get_fault_bits(void);
uint32_t nce_power_get_temperature_mc(void);
uint32_t nce_power_get_power_mw(void);
int nce_power_domain_is_on(enum nce_power_domain_id domain);
int nce_power_has_turbo_headroom(void);
void nce_power_set_temperature_mc(uint32_t temperature_mc);
void nce_power_get_snapshot(struct nce_power_snapshot *out);

#endif
