#ifndef NCE_FW_UPDATE_H
#define NCE_FW_UPDATE_H

#include <stdint.h>

#include "nce_fw/nce_fw_api.h"

#define NCE_FW_IMAGE_MAGIC 0x4e434546u
#define NCE_FW_UPDATE_SLOT_A 0u
#define NCE_FW_UPDATE_SLOT_B 1u

struct nce_fw_image_header {
    uint32_t magic;
    uint32_t header_size;
    uint32_t abi_version;
    uint32_t image_version;
    uint32_t image_size;
    uint32_t flags;
    uint32_t rollback_version;
    uint32_t payload_checksum;
};

struct nce_fw_update_status {
    uint32_t active_slot;
    uint32_t pending_slot;
    uint32_t current_version;
    uint32_t previous_boot_result;
    uint32_t last_error;
};

void nce_fw_update_reset(void);
int nce_fw_update_validate_header(const struct nce_fw_image_header *header,
                                  const uint8_t *payload,
                                  uint32_t payload_len);
int nce_fw_update_mark_pending(uint32_t slot, uint32_t image_version);
void nce_fw_update_record_boot_result(uint32_t result);
void nce_fw_update_get_status(struct nce_fw_update_status *out);

#endif
