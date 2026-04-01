# FURKAN OS - Makefile

AS      = nasm
CC      = gcc
LD      = ld
GRUB_MK = grub-mkrescue
QEMU    = qemu-system-i386

ASFLAGS = -f elf32

CFLAGS  = -m32 -ffreestanding -fno-stack-protector -fno-pic -nostdlib -nostdinc -Wall -Wextra -Iinclude -O2 -I.
LDFLAGS = -m elf_i386 -T linker.ld

KERNEL  = iso/boot/furkan.kernel
ISO     = furkan_os.iso

OBJS    = boot/boot.o \
          kernel/kernel.o \
          kernel/gfx.o \
          kernel/keyboard.o \
          kernel/terminal.o \
          kernel/desktop.o

all: $(ISO)

%.o: %.asm
	$(AS) $(ASFLAGS) $< -o $@

%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

$(KERNEL): $(OBJS)
	$(LD) $(LDFLAGS) -o $@ $(OBJS)
	@echo "[OK] Kernel: $(KERNEL)"

$(ISO): $(KERNEL)
	$(GRUB_MK) -o $(ISO) iso/
	@echo "[OK] ISO: $(ISO)"

run: $(ISO)
	$(QEMU) -cdrom $(ISO) -m 64M -vga std

run-nographic: $(ISO)
	$(QEMU) -cdrom $(ISO) -m 64M -nographic

clean:
	rm -f $(OBJS) $(KERNEL) $(ISO)
	@echo "Temizlendi."

.PHONY: all run run-nographic clean