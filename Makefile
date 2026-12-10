# ---------- tools ----------
CC := x86_64-elf-gcc
OBJCOPY := x86_64-elf-objcopy
NASM := nasm
MAKE := make

# ---------- flags ----------
CFLAGS := -std=gnu11 -Wall -Wextra -ffreestanding -fno-stack-protector -fno-PIC \
          -ffunction-sections -fno-omit-frame-pointer -fdata-sections -m64 -mno-mmx -mno-sse -mno-red-zone \
          -mcmodel=kernel -O2 -g \
          -I kernel/src/include\
          -MMD -MP

LDFLAGS := -nostdlib -static -Wl,-z,max-page-size=0x1000 -Wl,-z,noexecstack \
           -Wl,--gc-sections -Wl,-T,kernel/linker.ld

QEMU_ARGS :=

# ---------- files ----------
# Find all C source files recursively
SRC := $(shell find kernel/src -type f -name '*.c')
ASM_SRC := $(shell find kernel/src -type f -name '*.asm')

OBJ := $(patsubst kernel/src/%.c,out/%.o,$(SRC)) \
       $(patsubst kernel/src/%.asm,out/%.o,$(ASM_SRC)) \
       out/font.o

VERSION_FILE := ./conf/info.json
VERSION := $(shell jq -r '"\(.version_major).\(.version_minor).\(.version_build)"' $(VERSION_FILE))

KERNEL := out/kernel.elf
ISO    := out/lumaos_v$(VERSION).iso

# Where the kernel file goes inside the ISO.
# This must match the "path:" line in limine.conf (boot():/boot/kernel).
ISO_KERNEL := iso_root/kernel

.PHONY: all build-iso create-iso increment-version run run-bios run-headless clean complete

# the default target: build the ISO
all: build-iso

# link: all object files + the linker script -> kernel ELF
$(KERNEL): $(OBJ) kernel/linker.ld
	$(CC) $(LDFLAGS) -o $@ $(OBJ)

# Compile C source files recursively
out/%.o: kernel/src/%.c
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -c $< -o $@

out/%.o: kernel/src/%.asm
	@mkdir -p $(dir $@)
	$(NASM) -f elf64 $< -o $@

out/font.o: kernel/font.psf
	@mkdir -p out
	cd kernel && $(OBJCOPY) -I binary -O elf64-x86-64 -B i386:x86-64 font.psf ../out/font.o

build-iso: $(KERNEL) conf/limine.conf
	rm -f $(ISO)
	@$(MAKE) increment-version
	@$(MAKE) create-iso ISO=out/lumaos_v$$(jq -r '"\(.version_major).\(.version_minor).\(.version_build)"' conf/info.json).iso

# ISO: the kernel + limine.conf + the Limine files -> bootable ISO
create-iso: $(KERNEL) conf/limine.conf
	rm -rf iso_root
	mkdir -p iso_root/boot/limine iso_root/EFI/BOOT
	cp $(KERNEL) $(ISO_KERNEL)
	cp conf/limine.conf iso_root/boot/limine/
	cd limine-bin/
	@$(MAKE) clean && @$(MAKE) all
	cd ../
	cp limine-bin/limine-bios.sys limine-bin/limine-bios-cd.bin limine-bin/limine-uefi-cd.bin iso_root/boot/limine/
	cp limine-bin/BOOTX64.EFI iso_root/EFI/BOOT/
	xorriso -as mkisofs -R -r -J -b boot/limine/limine-bios-cd.bin \
	    -no-emul-boot -boot-load-size 4 -boot-info-table -hfsplus \
	    -apm-block-size 2048 --efi-boot boot/limine/limine-uefi-cd.bin \
	    -efi-boot-part --efi-boot-image --protective-msdos-label \
	    iso_root -o $(ISO)
	limine-bin/limine bios-install $(ISO)
	rm -rf iso_root
	sed 's/^PROJECT_NUMBER.*/PROJECT_NUMBER = v$(VERSION)/' Doxyfile > Doxyfile.tmp
	doxygen Doxyfile.tmp
	rm Doxyfile.tmp

increment-version:
	@tmp=$$(mktemp); \
	jq '.version_build += 1' conf/info.json > "$$tmp" && \
	mv "$$tmp" conf/info.json
	@echo "Version incremented"

# build and boot in QEMU (BIOS), with serial output in this terminal
run-bios:
	qemu-system-x86_64 -cdrom $(ISO) -serial file:logs/serial.log -monitor stdio $(QEMU_ARGS)

run:
	qemu-system-x86_64 -cdrom $(ISO) -bios /usr/share/edk2/x64/OVMF.4m.fd -serial file:logs/serial.log -monitor stdio $(QEMU_ARGS)

run-headless:
	qemu-system-x86_64 -cdrom $(ISO) -bios /usr/share/edk2/x64/OVMF.4m.fd -display none -vnc 192.168.2.15:0 -monitor stdio -serial file:logs/serial.log $(QEMU_ARGS)

complete:
	@$(MAKE) all
	@$(MAKE) run

# delete everything that was built
clean:
	rm -rf out iso_root

# header dependency files made by -MMD: rebuild a .o if a header it includes changes
-include $(OBJ:.o=.d)