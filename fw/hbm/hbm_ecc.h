#ifndef NCE_FW_HBM_ECC_H
#define NCE_FW_HBM_ECC_H

#include <stdint.h>

#include "nce_fw/nce_fw_api.h"

void nce_hbm_ecc_reset_all(void);
int nce_hbm_ecc_enable(uint32_t stack);
int nce_hbm_ecc_clear(uint32_t stack);
int nce_hbm_ecc_record(uint32_t stack, uint64_t corrected, uint64_t uncorrected);
uint64_t nce_hbm_ecc_corrected(uint32_t stack);
uint64_t nce_hbm_ecc_uncorrected(uint32_t stack);
uint32_t nce_hbm_ecc_fault_bits(uint32_t stack);

#endif
