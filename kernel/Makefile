BUILD := build
AS := nasm
CC := gcc
LD := ld

CFLAGS := -m64 -mcmodel=small -mno-red-zone -mno-mmx -mno-sse -mno-sse2 -mno-avx -fno-tree-vectorize -fno-pic -fno-pie \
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

$(BUILD)/kernel.o: kernel/kernel.c kernel/memory_map.h kernel/interrupts.h kernel/console.h kernel/pmm.h kernel/paging.h kernel/heap.h kernel/scheduler.h | $(BUILD)
	$(CC) $(CFLAGS) -c $< -o $@

$(BUILD)/memory_map.o: kernel/memory_map.c kernel/memory_map.h | $(BUILD)
	$(CC) $(CFLAGS) -c $< -o $@

$(BUILD)/keyboard.o: kernel/keyboard.c kernel/interrupts.h | $(BUILD)
	$(CC) $(CFLAGS) -c $< -o $@

$(BUILD)/console.o: kernel/console.c kernel/console.h | $(BUILD)
	$(CC) $(CFLAGS) -c $< -o $@

$(BUILD)/pmm.o: kernel/pmm.c kernel/pmm.h | $(BUILD)
	$(CC) $(CFLAGS) -c $< -o $@

$(BUILD)/heap.o: kernel/heap.c kernel/heap.h | $(BUILD)
	$(CC) $(CFLAGS) -c $< -o $@

$(BUILD)/paging.o: kernel/paging.c kernel/paging.h | $(BUILD)
	$(CC) $(CFLAGS) -c $< -o $@

$(BUILD)/interrupts-c.o: kernel/interrupts.c kernel/interrupts.h | $(BUILD)
	$(CC) $(CFLAGS) -c $< -o $@

$(BUILD)/scheduler.o: kernel/scheduler.c kernel/scheduler.h kernel/heap.h | $(BUILD)
	$(CC) $(CFLAGS) -c $< -o $@

$(BUILD)/kernel.elf: $(BUILD)/entry.o $(BUILD)/interrupts.o $(BUILD)/kernel.o $(BUILD)/memory_map.o $(BUILD)/keyboard.o $(BUILD)/console.o $(BUILD)/pmm.o $(BUILD)/paging.o $(BUILD)/heap.o $(BUILD)/interrupts-c.o $(BUILD)/scheduler.o linker.ld
	$(LD) $(LDFLAGS) -o $@ $(BUILD)/entry.o $(BUILD)/interrupts.o $(BUILD)/kernel.o $(BUILD)/memory_map.o $(BUILD)/keyboard.o $(BUILD)/console.o $(BUILD)/pmm.o $(BUILD)/paging.o $(BUILD)/heap.o $(BUILD)/interrupts-c.o $(BUILD)/scheduler.o
	grub-file --is-x86-multiboot2 $@

iso: $(BUILD)/kernel.elf
	mkdir -p $(BUILD)/iso/boot/grub
	cp $(BUILD)/kernel.elf $(BUILD)/iso/boot/kernel.elf
	cp grub/grub.cfg $(BUILD)/iso/boot/grub/grub.cfg
	grub-mkrescue -o $(BUILD)/nebula-kernel.iso $(BUILD)/iso

host-test: | $(BUILD)
	$(CC) $(HOST_CFLAGS) kernel/memory_map.c tests/test_memory_map.c -o $(BUILD)/test-memory-map
	$(BUILD)/test-memory-map
	$(CC) $(HOST_CFLAGS) kernel/pmm.c tests/test_pmm.c -o $(BUILD)/test-pmm
	$(BUILD)/test-pmm
	$(CC) $(HOST_CFLAGS) kernel/keyboard.c tests/test_keyboard.c -o $(BUILD)/test-keyboard
	$(CC) $(HOST_CFLAGS) kernel/console.c tests/test_console.c -o $(BUILD)/test-console
	$(BUILD)/test-console
	$(BUILD)/test-keyboard
	$(CC) $(HOST_CFLAGS) -DNEBULA_PAGING_HOST_TEST kernel/paging.c tests/test_paging.c -o $(BUILD)/test-paging
	$(BUILD)/test-paging
	$(CC) $(HOST_CFLAGS) kernel/heap.c tests/test_heap.c -o $(BUILD)/test-heap
	$(CC) $(HOST_CFLAGS) kernel/heap.c kernel/scheduler.c tests/test_scheduler.c -o $(BUILD)/test-scheduler
	$(BUILD)/test-scheduler
	$(BUILD)/test-heap

test: host-test iso
	@rm -f $(BUILD)/serial.log; { \
		sleep 5.5; printf 'sendkey a\n'; sleep 1; \
		printf 'sendkey h\nsendkey e\nsendkey l\nsendkey p\nsendkey ret\n'; sleep 0.5; \
		printf 'sendkey v\nsendkey e\nsendkey r\nsendkey s\nsendkey i\nsendkey o\nsendkey n\nsendkey ret\n'; sleep 0.5; \
		printf 'sendkey m\nsendkey e\nsendkey m\nsendkey i\nsendkey n\nsendkey f\nsendkey o\nsendkey ret\n'; sleep 0.5; \
		printf 'sendkey p\nsendkey m\nsendkey m\nsendkey ret\n'; sleep 0.5; \
		printf 'sendkey h\nsendkey e\nsendkey a\nsendkey p\nsendkey ret\n'; sleep 0.5; \
		printf 'sendkey c\nsendkey l\nsendkey e\nsendkey a\nsendkey r\nsendkey ret\n'; sleep 0.5; \
		printf 'quit\n'; \
	} | timeout 20s qemu-system-x86_64 \
		-machine q35 -m 256M -cdrom $(BUILD)/nebula-kernel.iso \
		-boot d -display none -monitor stdio -serial file:$(BUILD)/serial.log \
		-no-reboot -no-shutdown || true; \
		grep -q NEBULA_PAGING_INIT_OK $(BUILD)/serial.log || { cat $(BUILD)/serial.log; echo 'Missing paging initialization marker'; exit 1; }; \
		grep -q NEBULA_PAGING_4K_OK $(BUILD)/serial.log || { cat $(BUILD)/serial.log; echo 'Missing 4 KiB paging marker'; exit 1; }; \
		grep -q NEBULA_PAGING_PROTECTION_OK $(BUILD)/serial.log || { cat $(BUILD)/serial.log; echo 'Missing paging protection marker'; exit 1; }; \
		grep -q NEBULA_CONSOLE_OK $(BUILD)/serial.log || { cat $(BUILD)/serial.log; echo 'Missing console marker'; exit 1; }; \
		grep -q NEBULA_EXCEPTIONS_READY $(BUILD)/serial.log || { cat $(BUILD)/serial.log; echo 'Missing exception marker'; exit 1; }; \
		grep -q NEBULA_IDT_OK $(BUILD)/serial.log || { cat $(BUILD)/serial.log; echo 'Missing IDT marker'; exit 1; }; \
		grep -q NEBULA_EXCEPTION_INT3_OK $(BUILD)/serial.log || { cat $(BUILD)/serial.log; echo 'Missing INT3 marker'; exit 1; }; \
		grep -q NEBULA_EXCEPTION_GP_OK $(BUILD)/serial.log || { cat $(BUILD)/serial.log; echo 'Missing General Protection marker'; exit 1; }; \
		grep -q NEBULA_KEYBOARD_IRQ_READY $(BUILD)/serial.log || { cat $(BUILD)/serial.log; echo 'Missing keyboard-ready marker'; exit 1; }; \
		grep -q NEBULA_TIMER_OK $(BUILD)/serial.log || { cat $(BUILD)/serial.log; echo 'Missing timer marker'; exit 1; }; \
		grep -q NEBULA_KEYBOARD_CHAR_OK $(BUILD)/serial.log || { cat $(BUILD)/serial.log; echo 'Missing keyboard-character marker'; exit 1; }; \
		grep -q NEBULA_PMM_INIT_OK $(BUILD)/serial.log || { cat $(BUILD)/serial.log; echo 'Missing PMM initialization marker'; exit 1; }; \
		grep -q NEBULA_HEAP_INIT_OK $(BUILD)/serial.log || { cat $(BUILD)/serial.log; echo 'Missing heap initialization marker'; exit 1; }; \
		grep -q NEBULA_HEAP_GROWTH_OK $(BUILD)/serial.log || { cat $(BUILD)/serial.log; echo 'Missing heap growth marker'; exit 1; }; \
		grep -q NEBULA_SCHEDULER_INIT_OK $(BUILD)/serial.log || { cat $(BUILD)/serial.log; echo "Missing scheduler initialization marker"; exit 1; }; \
		grep -q NEBULA_SCHEDULER_OK $(BUILD)/serial.log || { cat $(BUILD)/serial.log; echo "Missing scheduler execution marker"; exit 1; }; \
		grep -q NEBULA_SCHEDULER_STRESS_OK $(BUILD)/serial.log || { cat $(BUILD)/serial.log; echo "Missing sustained scheduler stress marker"; exit 1; }; \\
		grep -q NEBULA_HEAP_ALLOC_OK $(BUILD)/serial.log || { cat $(BUILD)/serial.log; echo 'Missing heap allocation marker'; exit 1; }; \
		grep -q NEBULA_SHELL_HEAP_OK $(BUILD)/serial.log || { cat $(BUILD)/serial.log; echo 'Missing heap shell marker'; exit 1; }; \
		grep -q NEBULA_PMM_ALLOC_OK $(BUILD)/serial.log || { cat $(BUILD)/serial.log; echo 'Missing PMM allocation marker'; exit 1; }; \
		grep -q NEBULA_SHELL_PMM_OK $(BUILD)/serial.log || { cat $(BUILD)/serial.log; echo 'Missing PMM shell marker'; exit 1; }; \
		grep -q NEBULA_MEMORY_MAP_OK $(BUILD)/serial.log || { cat $(BUILD)/serial.log; echo 'Missing memory-map marker'; exit 1; }; \
		grep -q NEBULA_KERNEL_OK $(BUILD)/serial.log || { cat $(BUILD)/serial.log; echo 'Missing kernel marker'; exit 1; }; \
		grep -q NEBULA_SHELL_HELP_OK $(BUILD)/serial.log || { cat $(BUILD)/serial.log; echo 'Missing shell help marker'; exit 1; }; \
		grep -q NEBULA_SHELL_VERSION_OK $(BUILD)/serial.log || { cat $(BUILD)/serial.log; echo 'Missing shell version marker'; exit 1; }; \
		grep -q NEBULA_SHELL_MEMINFO_OK $(BUILD)/serial.log || { cat $(BUILD)/serial.log; echo 'Missing shell meminfo marker'; exit 1; }; \
		grep -q NEBULA_SHELL_CLEAR_OK $(BUILD)/serial.log || { cat $(BUILD)/serial.log; echo 'Missing shell clear marker'; exit 1; }; \
		echo 'QEMU boot, paging, memory, preemptive scheduler and NEBULA shell tests passed.'

clean:
	rm -rf $(BUILD)
