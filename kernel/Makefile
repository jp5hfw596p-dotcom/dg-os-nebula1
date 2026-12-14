BUILD := build
AS := nasm
CC := gcc
LD := ld

CFLAGS := -m64 -mcmodel=small -mno-red-zone -fno-pic -fno-pie \
          -ffreestanding -fno-stack-protector -fno-builtin \
          -Wall -Wextra -Werror -O2
LDFLAGS := -nostdlib -z max-page-size=0x1000 -T linker.ld

.PHONY: all clean iso test
all: iso

$(BUILD):
	mkdir -p $(BUILD)

$(BUILD)/entry.o: boot/entry.asm | $(BUILD)
	$(AS) -f elf64 $< -o $@

$(BUILD)/kernel.o: kernel/kernel.c | $(BUILD)
	$(CC) $(CFLAGS) -c $< -o $@

$(BUILD)/kernel.elf: $(BUILD)/entry.o $(BUILD)/kernel.o linker.ld
	$(LD) $(LDFLAGS) -o $@ $(BUILD)/entry.o $(BUILD)/kernel.o
	grub-file --is-x86-multiboot2 $@

iso: $(BUILD)/kernel.elf
	mkdir -p $(BUILD)/iso/boot/grub
	cp $(BUILD)/kernel.elf $(BUILD)/iso/boot/kernel.elf
	cp grub/grub.cfg $(BUILD)/iso/boot/grub/grub.cfg
	grub-mkrescue -o $(BUILD)/nebula-kernel.iso $(BUILD)/iso

test: iso
	@rm -f $(BUILD)/serial.log; status=0; timeout 15s qemu-system-x86_64 \
		-machine q35 -m 256M -cdrom $(BUILD)/nebula-kernel.iso \
		-boot d -display none -monitor none -serial file:$(BUILD)/serial.log \
		-no-reboot -no-shutdown || status=$$?; \
		if [ "$$status" -ne 124 ] && [ "$$status" -ne 0 ]; then exit "$$status"; fi; \
		grep -q 'NEBULA_MEMORY_MAP_OK' $(BUILD)/serial.log || \
		{ cat $(BUILD)/serial.log; echo 'Memory-map marker missing'; exit 1; }; \
		grep -q 'NEBULA_KERNEL_OK' $(BUILD)/serial.log || \
		{ cat $(BUILD)/serial.log; echo 'Kernel boot marker missing'; exit 1; }; \
		echo 'QEMU boot and memory-map tests passed.'

clean:
	rm -rf $(BUILD)
