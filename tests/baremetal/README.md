# Bare-Metal Validation Notes

This directory is reserved for board or emulator tests that start at
`fw/boot/reset_vector.S` and execute the firmware entry point on a RISC-V
target.

Suggested milestone checks:

1. Confirm `_start` initializes the stack and enters `nce_fw_reset_entry`.
2. Confirm `nce_fw_init()` reaches `NCE_POWER_STANDBY`.
3. Map the register blocks in `fw/hal/regmap.h` to the emulator or hardware
   model and replace the mock subsystem transitions with real MMIO polling.
4. Exercise `STANDBY -> ACTIVE -> TURBO -> ACTIVE -> STANDBY`.
5. Inject power, HBM ECC, optical BER, and watchdog faults and verify telemetry
   persists until host acknowledgment.
