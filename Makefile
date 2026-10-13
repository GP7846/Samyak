CROSS := riscv64-unknown-elf-
CC    := $(CROSS)gcc

CFLAGS := -march=rv32imac_zicsr -mabi=ilp32 -mcmodel=medany -Wall -Wextra -Wpedantic -Werror -O2 -ffreestanding -nostdlib -fno-builtin

LDFLAGS := -T linker.ld -nostdlib

SRCS_ASM := boot/boot.s boot/trap_entry.s boot/switch.s
SRCS_C   := kernel/main.c kernel/trap.c kernel/pmp.c kernel/sched.c kernel/syscall.c kernel/ipc.c kernel/alloc.c kernel/selftest.c kernel/fs.c kernel/power.c kernel/partition.c kernel/memcpy.c kernel/selftest_int.c kernel/selftest_fault.c user/lib.c drivers/driver.c drivers/virtio_mmio.c drivers/virtio_blk.c hal/hal_uart.c hal/hal_clint.c
OBJS     := $(SRCS_ASM:.s=.o) $(SRCS_C:.c=.o)

TARGET := samyak.elf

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

run: $(TARGET) disk.img
	qemu-system-riscv32 -M virt -bios none -nographic -smp 2 -kernel $(TARGET) \
	  -global virtio-mmio.force-legacy=false \
	  -drive file=disk.img,if=none,format=raw,id=hd0 \
	  -device virtio-blk-device,drive=hd0

clean:
	rm -f $(OBJS) $(TARGET)
	rm -f disk.img

.PHONY: all run clean
