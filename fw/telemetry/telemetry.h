#ifndef NCE_FW_TELEMETRY_H
#define NCE_FW_TELEMETRY_H

#include <stdint.h>

#include "nce_fw/nce_fw_api.h"

int nce_telemetry_snapshot(struct nce_fw_telemetry *out);
uint32_t nce_telemetry_fault_bits(void);

#endif
