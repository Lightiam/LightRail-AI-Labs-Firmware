#include "power_domains.h"

#define NCE_POWER_STANDBY_MW 12000u
#define NCE_POWER_ACTIVE_MW 420000u
#define NCE_POWER_TURBO_MW 560000u
#define NCE_POWER_THERMAL_LIMIT_MC 95000u
#define NCE_POWER_TURBO_LIMIT_MC 82000u

static struct nce_power_snapshot g_power;

static void set_all_domains(enum nce_power_domain_state state)
{
    uint32_t i;

    for (i = 0u; i < (uint32_t)NCE_DOMAIN_COUNT; ++i) {
        g_power.domains[i] = state;
    }
}

static void set_domain(enum nce_power_domain_id domain,
                       enum nce_power_domain_state state)
{
    if ((uint32_t)domain < (uint32_t)NCE_DOMAIN_COUNT) {
        g_power.domains[domain] = state;
    }
}

static void power_faulted_domains(void)
{
    uint32_t i;

    for (i = 0u; i < (uint32_t)NCE_DOMAIN_COUNT; ++i) {
        if (g_power.domains[i] == NCE_DOMAIN_ON) {
            g_power.domains[i] = NCE_DOMAIN_FAULTED;
        }
    }
}

void nce_power_reset_model(void)
{
    set_all_domains(NCE_DOMAIN_OFF);
    set_domain(NCE_DOMAIN_ALWAYS_ON, NCE_DOMAIN_ON);
    g_power.state = NCE_POWER_OFF;
    g_power.fault_bits = 0u;
    g_power.temperature_mc = 35000u;
    g_power.power_mw = 0u;
}

int nce_power_enter_off(void)
{
    if (g_power.state == NCE_POWER_FAULT) {
        return NCE_FW_ERR_FAULT;
    }

    set_all_domains(NCE_DOMAIN_OFF);
    set_domain(NCE_DOMAIN_ALWAYS_ON, NCE_DOMAIN_ON);
    g_power.state = NCE_POWER_OFF;
    g_power.power_mw = 0u;
    return NCE_FW_OK;
}

int nce_power_enter_standby(void)
{
    if (g_power.state == NCE_POWER_FAULT) {
        return NCE_FW_ERR_FAULT;
    }

    set_all_domains(NCE_DOMAIN_OFF);
    set_domain(NCE_DOMAIN_ALWAYS_ON, NCE_DOMAIN_ON);
    set_domain(NCE_DOMAIN_MGMT_CTRL, NCE_DOMAIN_ON);
    g_power.state = NCE_POWER_STANDBY;
    g_power.power_mw = NCE_POWER_STANDBY_MW;
    return NCE_FW_OK;
}

int nce_power_enter_active(void)
{
    if (g_power.state == NCE_POWER_FAULT) {
        return NCE_FW_ERR_FAULT;
    }
    if (g_power.state == NCE_POWER_OFF) {
        int rc = nce_power_enter_standby();
        if (rc != NCE_FW_OK) {
            return rc;
        }
    }
    if (g_power.temperature_mc >= NCE_POWER_THERMAL_LIMIT_MC) {
        return nce_power_enter_fault(NCE_FW_FAULT_THERMAL);
    }

    set_domain(NCE_DOMAIN_CORE_LOGIC, NCE_DOMAIN_ON);
    set_domain(NCE_DOMAIN_HBM0, NCE_DOMAIN_ON);
    set_domain(NCE_DOMAIN_HBM1, NCE_DOMAIN_ON);
    set_domain(NCE_DOMAIN_HBM2, NCE_DOMAIN_ON);
    set_domain(NCE_DOMAIN_HBM3, NCE_DOMAIN_ON);
    set_domain(NCE_DOMAIN_OPTICS, NCE_DOMAIN_ON);
    set_domain(NCE_DOMAIN_SERDES_TX, NCE_DOMAIN_ON);
    set_domain(NCE_DOMAIN_SERDES_RX, NCE_DOMAIN_ON);
    set_domain(NCE_DOMAIN_TURBO, NCE_DOMAIN_OFF);
    g_power.state = NCE_POWER_ACTIVE;
    g_power.power_mw = NCE_POWER_ACTIVE_MW;
    return NCE_FW_OK;
}

int nce_power_enter_turbo(void)
{
    if (g_power.state == NCE_POWER_FAULT) {
        return NCE_FW_ERR_FAULT;
    }
    if (g_power.state != NCE_POWER_ACTIVE) {
        return NCE_FW_ERR_STATE;
    }
    if (!nce_power_has_turbo_headroom()) {
        return NCE_FW_ERR_STATE;
    }

    set_domain(NCE_DOMAIN_TURBO, NCE_DOMAIN_ON);
    g_power.state = NCE_POWER_TURBO;
    g_power.power_mw = NCE_POWER_TURBO_MW;
    return NCE_FW_OK;
}

int nce_power_enter_fault(uint32_t fault_bits)
{
    g_power.fault_bits |= fault_bits;
    if (g_power.fault_bits == 0u) {
        g_power.fault_bits = NCE_FW_FAULT_POWER;
    }
    power_faulted_domains();
    set_domain(NCE_DOMAIN_ALWAYS_ON, NCE_DOMAIN_ON);
    set_domain(NCE_DOMAIN_MGMT_CTRL, NCE_DOMAIN_ON);
    g_power.state = NCE_POWER_FAULT;
    return NCE_FW_ERR_FAULT;
}

int nce_power_clear_faults(uint32_t fault_mask)
{
    if (fault_mask == 0u) {
        return NCE_FW_ERR_INVAL;
    }

    g_power.fault_bits &= ~fault_mask;
    if (g_power.fault_bits != 0u) {
        return NCE_FW_ERR_FAULT;
    }

    set_all_domains(NCE_DOMAIN_OFF);
    set_domain(NCE_DOMAIN_ALWAYS_ON, NCE_DOMAIN_ON);
    set_domain(NCE_DOMAIN_MGMT_CTRL, NCE_DOMAIN_ON);
    g_power.state = NCE_POWER_STANDBY;
    g_power.power_mw = NCE_POWER_STANDBY_MW;
    return NCE_FW_OK;
}

enum nce_power_state nce_power_get_state(void)
{
    return g_power.state;
}

uint32_t nce_power_get_fault_bits(void)
{
    return g_power.fault_bits;
}

uint32_t nce_power_get_temperature_mc(void)
{
    return g_power.temperature_mc;
}

uint32_t nce_power_get_power_mw(void)
{
    return g_power.power_mw;
}

int nce_power_domain_is_on(enum nce_power_domain_id domain)
{
    if ((uint32_t)domain >= (uint32_t)NCE_DOMAIN_COUNT) {
        return 0;
    }

    return g_power.domains[domain] == NCE_DOMAIN_ON;
}

int nce_power_has_turbo_headroom(void)
{
    return g_power.temperature_mc < NCE_POWER_TURBO_LIMIT_MC &&
           (g_power.fault_bits == 0u);
}

void nce_power_set_temperature_mc(uint32_t temperature_mc)
{
    g_power.temperature_mc = temperature_mc;
    if (temperature_mc >= NCE_POWER_THERMAL_LIMIT_MC) {
        (void)nce_power_enter_fault(NCE_FW_FAULT_THERMAL);
    } else if ((g_power.state == NCE_POWER_TURBO) &&
               (temperature_mc >= NCE_POWER_TURBO_LIMIT_MC)) {
        set_domain(NCE_DOMAIN_TURBO, NCE_DOMAIN_OFF);
        g_power.state = NCE_POWER_ACTIVE;
        g_power.power_mw = NCE_POWER_ACTIVE_MW;
    }
}

void nce_power_get_snapshot(struct nce_power_snapshot *out)
{
    uint32_t i;

    if (out == 0) {
        return;
    }

    out->state = g_power.state;
    out->fault_bits = g_power.fault_bits;
    out->temperature_mc = g_power.temperature_mc;
    out->power_mw = g_power.power_mw;
    for (i = 0u; i < (uint32_t)NCE_DOMAIN_COUNT; ++i) {
        out->domains[i] = g_power.domains[i];
    }
}
