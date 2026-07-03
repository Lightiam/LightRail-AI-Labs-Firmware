#include "fw_update.h"

static struct nce_fw_update_status g_update;

static uint32_t checksum_payload(const uint8_t *payload, uint32_t payload_len)
{
    uint32_t i;
    uint32_t checksum = 0u;

    for (i = 0u; i < payload_len; ++i) {
        checksum = (checksum << 5) | (checksum >> 27);
        checksum ^= payload[i];
    }

    return checksum;
}

void nce_fw_update_reset(void)
{
    g_update.active_slot = NCE_FW_UPDATE_SLOT_A;
    g_update.pending_slot = NCE_FW_UPDATE_SLOT_A;
    g_update.current_version = NCE_FW_VERSION;
    g_update.previous_boot_result = NCE_FW_OK;
    g_update.last_error = NCE_FW_OK;
}

int nce_fw_update_validate_header(const struct nce_fw_image_header *header,
                                  const uint8_t *payload,
                                  uint32_t payload_len)
{
    if ((header == 0) || ((payload == 0) && (payload_len != 0u))) {
        g_update.last_error = (uint32_t)(-NCE_FW_ERR_INVAL);
        return NCE_FW_ERR_INVAL;
    }
    if (header->magic != NCE_FW_IMAGE_MAGIC) {
        g_update.last_error = (uint32_t)(-NCE_FW_ERR_VERIFY);
        return NCE_FW_ERR_VERIFY;
    }
    if (header->header_size < sizeof(*header)) {
        g_update.last_error = (uint32_t)(-NCE_FW_ERR_VERIFY);
        return NCE_FW_ERR_VERIFY;
    }
    if ((header->abi_version != NCE_FW_ABI_VERSION) ||
        (header->image_size != payload_len)) {
        g_update.last_error = (uint32_t)(-NCE_FW_ERR_VERIFY);
        return NCE_FW_ERR_VERIFY;
    }
    if (checksum_payload(payload, payload_len) != header->payload_checksum) {
        g_update.last_error = (uint32_t)(-NCE_FW_ERR_VERIFY);
        return NCE_FW_ERR_VERIFY;
    }

    g_update.last_error = NCE_FW_OK;
    return NCE_FW_OK;
}

int nce_fw_update_mark_pending(uint32_t slot, uint32_t image_version)
{
    if ((slot != NCE_FW_UPDATE_SLOT_A) && (slot != NCE_FW_UPDATE_SLOT_B)) {
        g_update.last_error = (uint32_t)(-NCE_FW_ERR_INVAL);
        return NCE_FW_ERR_INVAL;
    }
    if (image_version < g_update.current_version) {
        g_update.last_error = (uint32_t)(-NCE_FW_ERR_VERIFY);
        return NCE_FW_ERR_VERIFY;
    }

    g_update.pending_slot = slot;
    g_update.current_version = image_version;
    g_update.last_error = NCE_FW_OK;
    return NCE_FW_OK;
}

void nce_fw_update_record_boot_result(uint32_t result)
{
    g_update.previous_boot_result = result;
    if (result == NCE_FW_OK) {
        g_update.active_slot = g_update.pending_slot;
    }
}

void nce_fw_update_get_status(struct nce_fw_update_status *out)
{
    if (out == 0) {
        return;
    }

    *out = g_update;
}
