#include "hbm_init.h"

#include "hbm_ecc.h"
#include "power/power_domains.h"

struct hbm_stack_model {
    enum nce_hbm_state state;
    uint32_t fault_bits;
};

static struct hbm_stack_model g_hbm[NCE_FW_HBM_STACKS];

static int valid_stack(uint32_t stack)
{
    return stack < NCE_FW_HBM_STACKS;
}

static enum nce_power_domain_id stack_domain(uint32_t stack)
{
    return (enum nce_power_domain_id)((uint32_t)NCE_DOMAIN_HBM0 + stack);
}

static int init_one_stack(uint32_t stack)
{
    if (!nce_power_domain_is_on(stack_domain(stack))) {
        g_hbm[stack].state = NCE_HBM_FAILED;
        g_hbm[stack].fault_bits |= NCE_FW_FAULT_HBM;
        return NCE_FW_ERR_STATE;
    }

    g_hbm[stack].state = NCE_HBM_CLOCKED;
    g_hbm[stack].state = NCE_HBM_TRAINING;
    if (nce_hbm_ecc_enable(stack) != NCE_FW_OK) {
        g_hbm[stack].state = NCE_HBM_FAILED;
        g_hbm[stack].fault_bits |= NCE_FW_FAULT_HBM;
        return NCE_FW_ERR_FAULT;
    }

    (void)nce_hbm_ecc_clear(stack);
    g_hbm[stack].state = NCE_HBM_READY;
    g_hbm[stack].fault_bits = 0u;
    return NCE_FW_OK;
}

void nce_hbm_reset_all(void)
{
    uint32_t i;

    nce_hbm_ecc_reset_all();
    for (i = 0u; i < NCE_FW_HBM_STACKS; ++i) {
        g_hbm[i].state = NCE_HBM_RESET;
        g_hbm[i].fault_bits = 0u;
    }
}

int nce_hbm_init_all(void)
{
    uint32_t i;
    int rc = NCE_FW_OK;

    for (i = 0u; i < NCE_FW_HBM_STACKS; ++i) {
        int stack_rc = init_one_stack(i);
        if (stack_rc != NCE_FW_OK) {
            rc = stack_rc;
        }
    }

    return rc;
}

int nce_hbm_shutdown_all(void)
{
    uint32_t i;

    for (i = 0u; i < NCE_FW_HBM_STACKS; ++i) {
        g_hbm[i].state = NCE_HBM_RESET;
    }

    return NCE_FW_OK;
}

int nce_hbm_scrub_stack(uint32_t stack)
{
    if (!valid_stack(stack)) {
        return NCE_FW_ERR_INVAL;
    }
    if ((g_hbm[stack].state != NCE_HBM_READY) &&
        (g_hbm[stack].state != NCE_HBM_DEGRADED)) {
        return NCE_FW_ERR_STATE;
    }

    return nce_hbm_ecc_clear(stack);
}

int nce_hbm_get_status(uint32_t stack, struct nce_hbm_stack_status *out)
{
    uint32_t ecc_faults;

    if (!valid_stack(stack) || (out == 0)) {
        return NCE_FW_ERR_INVAL;
    }

    ecc_faults = nce_hbm_ecc_fault_bits(stack);
    if ((g_hbm[stack].state == NCE_HBM_READY) &&
        (ecc_faults != 0u) &&
        (nce_hbm_ecc_uncorrected(stack) == 0u)) {
        g_hbm[stack].state = NCE_HBM_DEGRADED;
    }
    if (nce_hbm_ecc_uncorrected(stack) != 0u) {
        g_hbm[stack].state = NCE_HBM_FAILED;
    }

    out->state = g_hbm[stack].state;
    out->fault_bits = g_hbm[stack].fault_bits | ecc_faults;
    out->corrected_errors = nce_hbm_ecc_corrected(stack);
    out->uncorrected_errors = nce_hbm_ecc_uncorrected(stack);
    return NCE_FW_OK;
}

uint32_t nce_hbm_get_fault_bits(void)
{
    uint32_t i;
    uint32_t faults = 0u;

    for (i = 0u; i < NCE_FW_HBM_STACKS; ++i) {
        struct nce_hbm_stack_status status;
        if (nce_hbm_get_status(i, &status) == NCE_FW_OK) {
            faults |= status.fault_bits;
        }
    }

    return faults;
}
