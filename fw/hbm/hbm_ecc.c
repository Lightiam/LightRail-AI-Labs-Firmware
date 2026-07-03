#include "hbm_ecc.h"

#define NCE_HBM_CORRECTED_DEGRADE_THRESHOLD 1024u

struct hbm_ecc_state {
    uint8_t enabled;
    uint64_t corrected;
    uint64_t uncorrected;
};

static struct hbm_ecc_state g_ecc[NCE_FW_HBM_STACKS];

static int valid_stack(uint32_t stack)
{
    return stack < NCE_FW_HBM_STACKS;
}

void nce_hbm_ecc_reset_all(void)
{
    uint32_t i;

    for (i = 0u; i < NCE_FW_HBM_STACKS; ++i) {
        g_ecc[i].enabled = 0u;
        g_ecc[i].corrected = 0u;
        g_ecc[i].uncorrected = 0u;
    }
}

int nce_hbm_ecc_enable(uint32_t stack)
{
    if (!valid_stack(stack)) {
        return NCE_FW_ERR_INVAL;
    }

    g_ecc[stack].enabled = 1u;
    return NCE_FW_OK;
}

int nce_hbm_ecc_clear(uint32_t stack)
{
    if (!valid_stack(stack)) {
        return NCE_FW_ERR_INVAL;
    }

    g_ecc[stack].corrected = 0u;
    g_ecc[stack].uncorrected = 0u;
    return NCE_FW_OK;
}

int nce_hbm_ecc_record(uint32_t stack, uint64_t corrected, uint64_t uncorrected)
{
    if (!valid_stack(stack)) {
        return NCE_FW_ERR_INVAL;
    }
    if (g_ecc[stack].enabled == 0u) {
        return NCE_FW_ERR_STATE;
    }

    g_ecc[stack].corrected += corrected;
    g_ecc[stack].uncorrected += uncorrected;
    if (uncorrected != 0u) {
        return NCE_FW_ERR_FAULT;
    }

    return NCE_FW_OK;
}

uint64_t nce_hbm_ecc_corrected(uint32_t stack)
{
    if (!valid_stack(stack)) {
        return 0u;
    }

    return g_ecc[stack].corrected;
}

uint64_t nce_hbm_ecc_uncorrected(uint32_t stack)
{
    if (!valid_stack(stack)) {
        return 0u;
    }

    return g_ecc[stack].uncorrected;
}

uint32_t nce_hbm_ecc_fault_bits(uint32_t stack)
{
    if (!valid_stack(stack)) {
        return NCE_FW_FAULT_HBM;
    }
    if (g_ecc[stack].uncorrected != 0u) {
        return NCE_FW_FAULT_HBM;
    }
    if (g_ecc[stack].corrected >= NCE_HBM_CORRECTED_DEGRADE_THRESHOLD) {
        return NCE_FW_FAULT_HBM;
    }

    return 0u;
}
