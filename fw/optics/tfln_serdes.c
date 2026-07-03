#include "tfln_serdes.h"

#include "power/power_domains.h"
#include "tfln_inline_asm.h"

#define NCE_OPTICS_BER_DEGRADE_THRESHOLD 1000000ull
#define NCE_OPTICS_BER_FAULT_THRESHOLD 10000000ull

struct optical_lane_model {
    enum nce_optical_lane_state state;
    uint64_t ber_accum;
    uint32_t fault_bits;
    uint8_t locked;
};

static struct optical_lane_model g_lanes[NCE_FW_OPTICAL_LANES];

static int valid_lane(uint32_t lane)
{
    return lane < NCE_FW_OPTICAL_LANES;
}

static int optics_powered(void)
{
    return nce_power_domain_is_on(NCE_DOMAIN_OPTICS) &&
           nce_power_domain_is_on(NCE_DOMAIN_SERDES_TX) &&
           nce_power_domain_is_on(NCE_DOMAIN_SERDES_RX);
}

void nce_optics_reset_all(void)
{
    uint32_t i;

    for (i = 0u; i < NCE_FW_OPTICAL_LANES; ++i) {
        g_lanes[i].state = NCE_OPTICAL_LINK_DOWN;
        g_lanes[i].ber_accum = 0u;
        g_lanes[i].fault_bits = 0u;
        g_lanes[i].locked = 0u;
    }
}

int nce_optics_init_all(void)
{
    uint32_t i;

    if (!optics_powered()) {
        return NCE_FW_ERR_STATE;
    }

    for (i = 0u; i < NCE_FW_OPTICAL_LANES; ++i) {
        g_lanes[i].state = NCE_OPTICAL_LINK_TRAINING;
        nce_tfln_delay_cycles(16u);
        g_lanes[i].locked = 1u;
        g_lanes[i].state = NCE_OPTICAL_LINK_IDLE;
        g_lanes[i].fault_bits = 0u;
    }

    return NCE_FW_OK;
}

int nce_optics_shutdown_all(void)
{
    uint32_t i;

    for (i = 0u; i < NCE_FW_OPTICAL_LANES; ++i) {
        g_lanes[i].state = NCE_OPTICAL_LINK_DOWN;
        g_lanes[i].locked = 0u;
    }

    return NCE_FW_OK;
}

int nce_optics_set_lane_active(uint32_t lane, int active)
{
    if (!valid_lane(lane)) {
        return NCE_FW_ERR_INVAL;
    }
    if (g_lanes[lane].locked == 0u) {
        return NCE_FW_ERR_STATE;
    }
    if ((g_lanes[lane].state == NCE_OPTICAL_LINK_DEGRADED) ||
        (g_lanes[lane].state == NCE_OPTICAL_LINK_FAULT)) {
        return NCE_FW_ERR_FAULT;
    }

    g_lanes[lane].state = active ? NCE_OPTICAL_LINK_ACTIVE
                                 : NCE_OPTICAL_LINK_IDLE;
    return NCE_FW_OK;
}

int nce_optics_record_ber(uint32_t lane, uint64_t ber_delta)
{
    if (!valid_lane(lane)) {
        return NCE_FW_ERR_INVAL;
    }

    g_lanes[lane].ber_accum += ber_delta;
    if (g_lanes[lane].ber_accum >= NCE_OPTICS_BER_FAULT_THRESHOLD) {
        g_lanes[lane].state = NCE_OPTICAL_LINK_FAULT;
        g_lanes[lane].fault_bits |= NCE_FW_FAULT_OPTICAL;
        return NCE_FW_ERR_FAULT;
    }
    if (g_lanes[lane].ber_accum >= NCE_OPTICS_BER_DEGRADE_THRESHOLD) {
        g_lanes[lane].state = NCE_OPTICAL_LINK_DEGRADED;
        g_lanes[lane].fault_bits |= NCE_FW_FAULT_OPTICAL;
        return NCE_FW_ERR_STATE;
    }

    return NCE_FW_OK;
}

int nce_optics_get_lane_status(uint32_t lane, struct nce_optical_lane_status *out)
{
    if (!valid_lane(lane) || (out == 0)) {
        return NCE_FW_ERR_INVAL;
    }

    out->state = g_lanes[lane].state;
    out->ber_accum = g_lanes[lane].ber_accum;
    out->fault_bits = g_lanes[lane].fault_bits;
    out->locked = g_lanes[lane].locked;
    return NCE_FW_OK;
}

uint32_t nce_optics_get_fault_bits(void)
{
    uint32_t i;
    uint32_t faults = 0u;

    for (i = 0u; i < NCE_FW_OPTICAL_LANES; ++i) {
        faults |= g_lanes[i].fault_bits;
    }

    return faults;
}
