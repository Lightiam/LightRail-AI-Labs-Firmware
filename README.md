# LightRail AI Labs Firmware

Freestanding C firmware scaffold for the LightRail Gen3 Neural Compute Engine
(NCE). The tree follows the design document architecture: a small RISC-V boot
path, typed HAL/register helpers, subsystem state machines, snapshot telemetry,
fault containment, and a versioned host-facing C ABI for LightOS integration.

## Repository Layout

```text
fw/
  boot/       Reset vector and firmware entry point
  hal/        MMIO, CSR, and register map helpers
  power/      Power domains and DVFS state machine
  hbm/        HBM4 bring-up and ECC counters
  optics/     TFLN SerDes lane state and BER accounting
  compute/    Queue submission and watchdog tracking
  telemetry/  Host-visible telemetry snapshots
  update/     Versioned image header and A/B update state
include/
  nce_fw/     Stable firmware ABI consumed by LightOS
tests/
  mocks/      Host-side state-machine tests
  baremetal/  Notes for RISC-V emulator or board tests
```

## Host API

The stable ABI is declared in `include/nce_fw/nce_fw_api.h`:

```c
int nce_fw_init(void);
int nce_fw_set_power_state(enum nce_power_state target);
enum nce_power_state nce_fw_get_power_state(void);
int nce_fw_get_telemetry(struct nce_fw_telemetry *out);
int nce_fw_submit_queue_desc(const struct nce_work_desc *desc);
int nce_fw_ack_fault(uint32_t fault_mask);
int nce_fw_get_capabilities(struct nce_fw_caps *out);
```

## Build

The default target builds a firmware library with a host C compiler:

```sh
make
```

Run the mock state-machine tests:

```sh
make test
```

Build just the RISC-V reset-vector object when a bare-metal toolchain is
available:

```sh
make riscv RISCV_CC=riscv64-unknown-elf-gcc
```

The current code keeps real hardware access behind `fw/hal/` and modeled
subsystem transitions. Bring-up on hardware should replace the model internals
with MMIO polling while preserving the public ABI and telemetry layout.
