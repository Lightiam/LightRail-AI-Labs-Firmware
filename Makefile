CC ?= cc
AR ?= ar
RISCV_CC ?= riscv64-unknown-elf-gcc

BUILD_DIR := build

INCLUDES := -Iinclude -Ifw
WARNINGS := -Wall -Wextra -Werror
FW_CFLAGS := -std=c11 $(WARNINGS) -ffreestanding -fno-builtin $(INCLUDES)
HOST_CFLAGS := -std=c11 $(WARNINGS) $(INCLUDES)

FW_SRCS := \
	fw/boot/fw_main.c \
	fw/power/power_domains.c \
	fw/power/dvfs_state_machine.c \
	fw/hbm/hbm_init.c \
	fw/hbm/hbm_ecc.c \
	fw/optics/tfln_serdes.c \
	fw/compute/nce_queues.c \
	fw/compute/watchdog.c \
	fw/telemetry/telemetry.c \
	fw/update/fw_update.c

FW_OBJS := $(patsubst %.c,$(BUILD_DIR)/%.o,$(FW_SRCS))
HOST_TEST := $(BUILD_DIR)/tests/mocks/test_firmware

.PHONY: all clean test riscv

all: $(BUILD_DIR)/libnce_fw.a

$(BUILD_DIR)/libnce_fw.a: $(FW_OBJS)
	$(AR) rcs $@ $^

$(BUILD_DIR)/%.o: %.c
	@mkdir -p $(dir $@)
	$(CC) $(FW_CFLAGS) -c $< -o $@

$(HOST_TEST): tests/mocks/test_firmware.c $(FW_SRCS)
	@mkdir -p $(dir $@)
	$(CC) $(HOST_CFLAGS) tests/mocks/test_firmware.c $(FW_SRCS) -o $@

test: $(HOST_TEST)
	$(HOST_TEST)

riscv:
	@mkdir -p $(BUILD_DIR)/riscv/fw/boot
	$(RISCV_CC) $(FW_CFLAGS) -march=rv64imac -mabi=lp64 -c fw/boot/reset_vector.S -o $(BUILD_DIR)/riscv/fw/boot/reset_vector.o

clean:
	rm -rf $(BUILD_DIR)
