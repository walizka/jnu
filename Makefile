# yadwOS + the JNU kernel, x86 port (ESP32 port: see arch/esp32/README.md)
CC      = gcc
CFLAGS  = -m32 -ffreestanding -fno-pie -fno-stack-protector -fno-builtin -Os -Wall -Wextra -Ikernel -Iyadwos -DFS_ARENA=65536
LDFLAGS = -m32 -nostdlib -no-pie -Wl,--build-id=none -T arch/x86/linker.ld

KERNEL = kernel/console.c kernel/ramfs.c kernel/kmain.c arch/x86/hal.c
OS     = yadwos/init.c yadwos/shell.c yadwos/script.c yadwos/pkg.c
SRC    = $(KERNEL) $(OS)
OBJ = $(SRC:.c=.o) arch/x86/boot.o

jnu.elf: $(OBJ) arch/x86/linker.ld
	$(CC) $(LDFLAGS) -o $@ $(OBJ)
	@size $@

%.o: %.c kernel/jnu.h kernel/hal.h yadwos/yadwos.h
	$(CC) $(CFLAGS) -c $< -o $@
%.o: %.S
	$(CC) -m32 -c $< -o $@

run: jnu.elf
	tools/jnu-term --qemu jnu.elf

run-serial: jnu.elf
	qemu-system-i386 -kernel jnu.elf -nographic

clean:
	rm -f $(OBJ) jnu.elf

.PHONY: run run-serial clean
