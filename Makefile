# yadwOS + the JNU kernel, x86 port (ESP32 port: see arch/esp32/README.md)
CC      = gcc
CFLAGS  = -m32 -ffreestanding -fno-pie -fno-stack-protector -fno-builtin -Os -Wall -Wextra -Ikernel -Iyadwos -DFS_ARENA=65536 -DNVARS=512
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
	rm -f $(OBJ) jnu.elf yadwos.iso

.PHONY: run run-serial clean iso

# Live USB / ISO for real PCs (BIOS and UEFI), booted by Limine.
# Write it to a pendrive with: sudo dd if=yadwos.iso of=/dev/sdX bs=4M conv=fsync
LIMINE_DIR ?= /usr/share/limine
# The apps from yadwos-packages (cloned next to this repo) come along on the stick.
PKG_DIR ?= ../yadwos-packages
yadwos.iso: jnu.elf tools/iso/limine.conf $(wildcard $(PKG_DIR)/*.jsh)
	rm -rf build-iso && mkdir -p build-iso/boot/limine build-iso/EFI/BOOT
	cp jnu.elf build-iso/boot/
	for f in $(PKG_DIR)/*.jsh; do printf '\001%s\n' "$$(basename $$f .jsh)"; cat $$f; done > build-iso/boot/apps.bundle
	cp tools/iso/limine.conf $(LIMINE_DIR)/limine-bios.sys $(LIMINE_DIR)/limine-bios-cd.bin \
	   $(LIMINE_DIR)/limine-uefi-cd.bin build-iso/boot/limine/
	cp $(LIMINE_DIR)/BOOTX64.EFI $(LIMINE_DIR)/BOOTIA32.EFI build-iso/EFI/BOOT/
	xorriso -as mkisofs -R -r -J -b boot/limine/limine-bios-cd.bin -no-emul-boot -boot-load-size 4 \
	   -boot-info-table -hfsplus -apm-block-size 2048 --efi-boot boot/limine/limine-uefi-cd.bin \
	   -efi-boot-part --efi-boot-image --protective-msdos-label build-iso -o $@ 2>/dev/null
	limine bios-install $@
	rm -rf build-iso

iso: yadwos.iso

# yadwsh: the yadwOS shell as a normal program (yadwOS PC on the BSD-based JNU kernel, FreeBSD, Linux, macOS)
HOSTCC ?= cc
yadwsh: kernel/console.c kernel/ramfs.c arch/posix/hal_posix.c $(OS) kernel/jnu.h kernel/hal.h yadwos/yadwos.h
	$(HOSTCC) -O2 -Wall -Wextra -Ikernel -Iyadwos -DFS_ARENA=262144 -DNVARS=512 \
	  -DJNU_VERSION="\"$$(uname -r | cut -d- -f1)\"" -o $@ kernel/console.c kernel/ramfs.c arch/posix/hal_posix.c $(OS)
