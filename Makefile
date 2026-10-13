CROSS := riscv64-unknown-elf-
CC    := $(CROSS)gcc

CFLAGS := -march=rv32imac_zicsr -mabi=ilp32 -mcmodel=medany -Wall -Wextra -Wpedantic -Werror -O2 -ffreestanding -nostdlib -fno-builtin

LDFLAGS := -T linker.ld -nostdlib

# Common source files (kernel + drivers + user lib)
SRCS_ASM := boot/boot.s boot/trap_entry.s boot/switch.s
SRCS_C_COMMON := kernel/main.c kernel/trap.c kernel/pmp.c kernel/sched.c \
                 kernel/syscall.c kernel/ipc.c kernel/alloc.c kernel/fs.c \
                 kernel/power.c kernel/partition.c kernel/memcpy.c \
                 user/lib.c drivers/driver.c drivers/virtio_mmio.c \
                 drivers/virtio_blk.c hal/hal_uart.c hal/hal_clint.c

# Test-only source files
SRCS_C_TEST := tests/selftest.c tests/selftest_int.c tests/selftest_fault.c tests/selftest_bound.c tests/selftest_stress.c tests/selftest_long.c tests/selftest_concur.c

# Pick sources based on TEST flag
ifeq ($(TEST),1)
CFLAGS += -DTEST_BUILD
SRCS_C := $(SRCS_C_COMMON) $(SRCS_C_TEST)
TARGET := samyak-test.elf
else
SRCS_C := $(SRCS_C_COMMON)
TARGET := samyak.elf
endif

OBJS := $(SRCS_ASM:.s=.o) $(SRCS_C:.c=.o)

all: $(TARGET) disk.img

disk.img:
	@dd if=/dev/zero of=disk.img bs=512 count=16 2>/dev/null
	@echo "[make] disk.img created"

%.o: %.s
	$(CC) $(CFLAGS) -c $< -o $@

%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

$(TARGET): $(OBJS) linker.ld
	$(CC) $(CFLAGS) $(LDFLAGS) $(OBJS) -o $@
	@echo "[make] built $(TARGET)"

run: $(TARGET) disk.img
	qemu-system-riscv32 -M virt -bios none -nographic -smp 2 -kernel $(TARGET) \
	  -global virtio-mmio.force-legacy=false \
	  -drive file=disk.img,if=none,format=raw,id=hd0 \
	  -device virtio-blk-device,drive=hd0

clean:
	rm -f boot/*.o kernel/*.o drivers/*.o hal/*.o user/*.o tests/*.o
	rm -f samyak.elf samyak-test.elf disk.img

.PHONY: all run clean
