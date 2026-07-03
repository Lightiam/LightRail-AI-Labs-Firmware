#include <assert.h>
#include <stdint.h>
#include <stdio.h>

#include "compute/nce_queues.h"
#include "compute/watchdog.h"
#include "hbm/hbm_ecc.h"
#include "nce_fw/nce_fw_api.h"
#include "optics/tfln_serdes.h"

static void test_init_and_caps(void)
{
    struct nce_fw_caps caps;
    struct nce_fw_telemetry telemetry;

    assert(nce_fw_init() == NCE_FW_OK);
    assert(nce_fw_get_power_state() == NCE_POWER_STANDBY);
    assert(nce_fw_get_capabilities(&caps) == NCE_FW_OK);
    assert(caps.abi_version == NCE_FW_ABI_VERSION);
    assert(caps.hbm_stacks == NCE_FW_HBM_STACKS);
    assert(caps.optical_lanes == NCE_FW_OPTICAL_LANES);
    assert(caps.queues == NCE_FW_QUEUES);
    assert(nce_fw_get_telemetry(&telemetry) == NCE_FW_OK);
    assert(telemetry.power_state == (uint32_t)NCE_POWER_STANDBY);
}

static void test_active_submit_and_complete(void)
{
    struct nce_work_desc desc = {
        .opcode = 1u,
        .src_addr = 0x10000000ull,
        .dst_addr = 0x20000000ull,
        .length = 4096u,
        .qos_class = 3u,
        .flags = NCE_WORK_FLAG_SYNC,
        .completion_addr = 0x30000000ull,
    };
    struct nce_fw_telemetry telemetry;

    assert(nce_fw_set_power_state(NCE_POWER_ACTIVE) == NCE_FW_OK);
    assert(nce_fw_get_power_state() == NCE_POWER_ACTIVE);
    assert(nce_fw_submit_queue_desc(&desc) == NCE_FW_OK);
    assert(nce_fw_get_telemetry(&telemetry) == NCE_FW_OK);
    assert(telemetry.queue_depth[3] == 1u);
    assert(nce_compute_complete(3u) == NCE_FW_OK);
    assert(nce_fw_get_telemetry(&telemetry) == NCE_FW_OK);
    assert(telemetry.queue_depth[3] == 0u);
}

static void test_turbo_and_derate(void)
{
    assert(nce_fw_set_power_state(NCE_POWER_TURBO) == NCE_FW_OK);
    assert(nce_fw_get_power_state() == NCE_POWER_TURBO);
    assert(nce_fw_set_power_state(NCE_POWER_ACTIVE) == NCE_FW_OK);
    assert(nce_fw_get_power_state() == NCE_POWER_ACTIVE);
}

static void test_fault_telemetry_and_ack(void)
{
    struct nce_fw_telemetry telemetry;

    assert(nce_optics_record_ber(0u, 10000000ull) == NCE_FW_ERR_FAULT);
    assert(nce_fw_get_telemetry(&telemetry) == NCE_FW_OK);
    assert((telemetry.fault_bits & NCE_FW_FAULT_OPTICAL) != 0u);
    assert(telemetry.power_state == (uint32_t)NCE_POWER_FAULT);
    assert(nce_fw_submit_queue_desc(0) == NCE_FW_ERR_FAULT);
    assert(nce_fw_ack_fault(NCE_FW_FAULT_OPTICAL) == NCE_FW_OK);
    assert(nce_fw_get_power_state() == NCE_POWER_STANDBY);
}

static void test_hbm_and_watchdog_fault_paths(void)
{
    struct nce_work_desc desc = {
        .opcode = 2u,
        .src_addr = 0x11000000ull,
        .dst_addr = 0x22000000ull,
        .length = 64u,
        .qos_class = 1u,
        .flags = 0u,
        .completion_addr = 0x33000000ull,
    };
    struct nce_fw_telemetry telemetry;

    assert(nce_fw_set_power_state(NCE_POWER_ACTIVE) == NCE_FW_OK);
    assert(nce_hbm_ecc_record(0u, 0u, 1u) == NCE_FW_ERR_FAULT);
    assert(nce_fw_get_telemetry(&telemetry) == NCE_FW_OK);
    assert((telemetry.fault_bits & NCE_FW_FAULT_HBM) != 0u);
    assert(telemetry.power_state == (uint32_t)NCE_POWER_FAULT);
    assert(nce_fw_ack_fault(NCE_FW_FAULT_HBM) == NCE_FW_OK);

    assert(nce_fw_set_power_state(NCE_POWER_ACTIVE) == NCE_FW_OK);
    assert(nce_fw_submit_queue_desc(&desc) == NCE_FW_OK);
    nce_watchdog_advance(NCE_WATCHDOG_TIMEOUT_TICKS + 1u);
    assert(nce_fw_get_telemetry(&telemetry) == NCE_FW_OK);
    assert((telemetry.fault_bits & NCE_FW_FAULT_WATCHDOG) != 0u);
    assert((telemetry.fault_bits & NCE_FW_FAULT_COMPUTE) != 0u);
    assert(telemetry.power_state == (uint32_t)NCE_POWER_FAULT);
    assert(telemetry.watchdog_events == 1u);
}

int main(void)
{
    test_init_and_caps();
    test_active_submit_and_complete();
    test_turbo_and_derate();
    test_fault_telemetry_and_ack();
    test_hbm_and_watchdog_fault_paths();
    puts("nce firmware mock tests passed");
    return 0;
}
