#ifndef NCE_FW_HAL_REGMAP_H
#define NCE_FW_HAL_REGMAP_H

#include <stdint.h>

#define NCE_REG_BASE_POWER 0x00000000u
#define NCE_REG_BASE_HBM 0x00010000u
#define NCE_REG_BASE_OPTICS 0x00020000u
#define NCE_REG_BASE_COMPUTE 0x00030000u
#define NCE_REG_BASE_TELEMETRY 0x00040000u
#define NCE_REG_BASE_UPDATE 0x00050000u

#define NCE_REG_POWER_CTRL 0x0000u
#define NCE_REG_POWER_STATUS 0x0004u
#define NCE_REG_POWER_FAULT 0x0008u
#define NCE_REG_POWER_TEMP_MC 0x000cu
#define NCE_REG_POWER_MW 0x0010u

#define NCE_REG_HBM_STRIDE 0x100u
#define NCE_REG_HBM_CTRL 0x0000u
#define NCE_REG_HBM_STATUS 0x0004u
#define NCE_REG_HBM_ECC_CORR_LO 0x0010u
#define NCE_REG_HBM_ECC_CORR_HI 0x0014u
#define NCE_REG_HBM_ECC_UNCORR_LO 0x0018u
#define NCE_REG_HBM_ECC_UNCORR_HI 0x001cu

#define NCE_REG_OPTICS_LANE_STRIDE 0x40u
#define NCE_REG_OPTICS_CTRL 0x0000u
#define NCE_REG_OPTICS_STATUS 0x0004u
#define NCE_REG_OPTICS_BER_LO 0x0008u
#define NCE_REG_OPTICS_BER_HI 0x000cu

#define NCE_REG_QUEUE_STRIDE 0x80u
#define NCE_REG_QUEUE_CTRL 0x0000u
#define NCE_REG_QUEUE_DEPTH 0x0004u
#define NCE_REG_QUEUE_DOORBELL 0x0008u
#define NCE_REG_QUEUE_FAULT 0x000cu

#define NCE_REG_BIT_ENABLE (1u << 0)
#define NCE_REG_BIT_RESET_N (1u << 1)
#define NCE_REG_BIT_READY (1u << 2)
#define NCE_REG_BIT_FAULT (1u << 31)

static inline uint32_t nce_reg_hbm_offset(uint32_t stack, uint32_t reg)
{
    return NCE_REG_BASE_HBM + (stack * NCE_REG_HBM_STRIDE) + reg;
}

static inline uint32_t nce_reg_optics_offset(uint32_t lane, uint32_t reg)
{
    return NCE_REG_BASE_OPTICS + (lane * NCE_REG_OPTICS_LANE_STRIDE) + reg;
}

static inline uint32_t nce_reg_queue_offset(uint32_t queue, uint32_t reg)
{
    return NCE_REG_BASE_COMPUTE + (queue * NCE_REG_QUEUE_STRIDE) + reg;
}

#endif
