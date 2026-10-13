CROSS := riscv64-unknown-elf-
CC    := $(CROSS)gcc

CFLAGS := -march=rv32imac_zicsr -mabi=ilp32 -mcmodel=medany -Wall -Wextra -Wpedantic -Werror -O2 -ffreestanding -nostdlib -fno-builtin

LDFLAGS := -T linker.ld -nostdlib

SRCS_ASM := boot/boot.s boot/trap_entry.s boot/switch.s
SRCS_C   := kernel/main.c kernel/trap.c kernel/pmp.c kernel/sched.c kernel/syscall.c kernel/ipc.c kernel/alloc.c kernel/selftest.c user/lib.c drivers/driver.c drivers/virtio_mmio.c hal/hal_uart.c hal/hal_clint.c
OBJS     := $(SRCS_ASM:.s=.o) $(SRCS_C:.c=.o)

TARGET := samyak.elf

all: $(TARGET)

%.o: %.s
	$(CC) $(CFLAGS) -c $< -o $@

%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

$(TARGET): $(OBJS) linker.ld
	$(CC) $(CFLAGS) $(LDFLAGS) $(OBJS) -o $@

run: $(TARGET)
	qemu-system-riscv32 -M virt -bios none -nographic -kernel $(TARGET)

clean:
	rm -f $(OBJS) $(TARGET)

.PHONY: all run clean
