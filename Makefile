# JNU — budowanie portu x86 (port ESP32: patrz arch/esp32/README.md)
CC      = gcc
CFLAGS  = -m32 -ffreestanding -fno-pie -fno-stack-protector -fno-builtin -Os -Wall -Wextra -Ikernel
LDFLAGS = -m32 -nostdlib -no-pie -Wl,--build-id=none -T arch/x86/linker.ld

SRC = kernel/console.c kernel/ramfs.c kernel/shell.c kernel/kmain.c arch/x86/hal.c
OBJ = $(SRC:.c=.o) arch/x86/boot.o

jnu.elf: $(OBJ) arch/x86/linker.ld
	$(CC) $(LDFLAGS) -o $@ $(OBJ)
	@size $@

%.o: %.c kernel/jnu.h kernel/hal.h
	$(CC) $(CFLAGS) -c $< -o $@
%.o: %.S
	$(CC) -m32 -c $< -o $@

run: jnu.elf
	qemu-system-i386 -kernel jnu.elf -serial stdio

run-serial: jnu.elf
	qemu-system-i386 -kernel jnu.elf -nographic

clean:
	rm -f $(OBJ) jnu.elf

.PHONY: run run-serial clean
