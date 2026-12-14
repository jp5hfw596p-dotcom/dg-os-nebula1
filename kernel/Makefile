BUILD := build
AS := nasm
CC := gcc
LD := ld

CFLAGS := -m64 -mcmodel=small -mno-red-zone -fno-pic -fno-pie \
          -ffreestanding -fno-stack-protector -fno-builtin \
          -Wall -Wextra -Werror -O2
HOST_CFLAGS := -std=c11 -Wall -Wextra -Werror -O2
LDFLAGS := -nostdlib -z max-page-size=0x1000 -T linker.ld

.PHONY: all clean iso host-test test
all: iso

$(BUILD):
	mkdir -p $(BUILD)

$(BUILD)/entry.o: boot/entry.asm | $(BUILD)
	$(AS) -f elf64 $< -o $@

$(BUILD)/interrupts.o: boot/interrupts.asm | $(BUILD)
	$(AS) -f elf64 $< -o $@

$(BUILD)/kernel.o: kernel/kernel.c kernel/memory_map.h kernel/interrupts.h | $(BUILD)
	$(CC) $(CFLAGS) -c $< -o $@

$(BUILD)/memory_map.o: kernel/memory_map.c kernel/memory_map.h | $(BUILD)
	$(CC) $(CFLAGS) -c $< -o $@

$(BUILD)/keyboard.o: kernel/keyboard.c kernel/interrupts.h | $(BUILD)
	$(CC) $(CFLAGS) -c $< -o $@

$(BUILD)/interrupts-c.o: kernel/interrupts.c kernel/interrupts.h | $(BUILD)
	$(CC) $(CFLAGS) -c $< -o $@

$(BUILD)/kernel.elf: $(BUILD)/entry.o $(BUILD)/interrupts.o $(BUILD)/kernel.o $(BUILD)/memory_map.o $(BUILD)/keyboard.o $(BUILD)/interrupts-c.o linker.ld
	$(LD) $(LDFLAGS) -o $@ $(BUILD)/entry.o $(BUILD)/interrupts.o $(BUILD)/kernel.o $(BUILD)/memory_map.o $(BUILD)/keyboard.o $(BUILD)/interrupts-c.o
	grub-file --is-x86-multiboot2 $@

iso: $(BUILD)/kernel.elf
	mkdir -p $(BUILD)/iso/boot/grub
	cp $(BUILD)/kernel.elf $(BUILD)/iso/boot/kernel.elf
	cp grub/grub.cfg $(BUILD)/iso/boot/grub/grub.cfg
	grub-mkrescue -o $(BUILD)/nebula-kernel.iso $(BUILD)/iso

host-test: | $(BUILD)
	$(CC) $(HOST_CFLAGS) kernel/memory_map.c tests/test_memory_map.c -o $(BUILD)/test-memory-map
	$(BUILD)/test-memory-map
	$(CC) $(HOST_CFLAGS) kernel/keyboard.c tests/test_keyboard.c -o $(BUILD)/test-keyboard
	$(BUILD)/test-keyboard

test: host-test iso
	@rm -f $(BUILD)/serial.log; status=0; { sleep 1; printf 'sendkey a\\n'; sleep 1; printf 'quit\\n'; } | timeout 15s qemu-system-x86_64 \
		-machine q35 -m 256M -cdrom $(BUILD)/nebula-kernel.iso \
		-boot d -display none -monitor stdio -serial file:$(BUILD)/serial.log \
		-no-reboot -no-shutdown || status=$?; \
		if [ "$$status" -ne 124 ] && [ "$$status" -ne 0 ]; then exit "$$status"; fi; \
		for marker in NEBULA_EXCEPTIONS_READY NEBULA_IDT_OK NEBULA_EXCEPTION_INT3_OK NEBULA_EXCEPTION_GP_OK NEBULA_KEYBOARD_IRQ_READY NEBULA_TIMER_OK NEBULA_KEYBOARD_CHAR_OK NEBULA_MEMORY_MAP_OK NEBULA_KERNEL_OK; do \
			grep -q "$$marker" $(BUILD)/serial.log || \
			{ cat $(BUILD)/serial.log; echo "Required marker missing: $$marker"; exit 1; }; \
		done; \
		echo 'QEMU boot, exception IDT, timer and keyboard-init tests passed.'

clean:
	rm -rf $(BUILD)
