# DG NEBULA Kernel Lab

An experimental, original x86-64 kernel written in C and Assembly. It does **not** use or link the Linux or Android kernel. GRUB is used only as a temporary Multiboot2 bootloader; the kernel itself is our own code.

## Current milestone: v0.10 — kernel heap foundation

- Boot on x86-64 through Multiboot2 and enter 64-bit long mode.
- Establish an initial identity map for the first 1 GiB using 2 MiB pages.
- Split 2 MiB mappings into 4 KiB page tables on demand.
- Provide 4 KiB map, unmap, and virtual-to-physical translation APIs.
- Keep the initial identity map intact around a modified page by restoring its original mapping after the self-test.
- Validate paging helpers with host unit tests and exercise live page-table changes in QEMU.
- Add a 64 KiB aligned kernel heap with 16-byte aligned allocations, splitting and coalescing of free blocks, and rejection of invalid/double frees.
- Validate heap allocation, freeing, exhaustion and coalescing with host unit tests and the live QEMU shell.
- Retain the Multiboot2 memory-map parser, physical frame allocator, paging, IDT, timer, keyboard and shell.

The current paging implementation deliberately supports only the first 1 GiB identity-mapped address window. Page-table allocation is bounded; exhaustion is reported to the caller rather than overwriting memory. It uses a bounded pool of 16 page tables, is single-core and not thread-safe, and does not yet provide per-process address spaces, demand paging, swap, or a page-backed expandable heap. The v0.10 heap is a fixed 64 KiB kernel arena in BSS; it is not yet dynamically grown from physical frames.

## Build locally (Ubuntu)

Install: `gcc binutils make nasm grub-pc-bin xorriso qemu-system-x86`

Then run:

```sh
make
make test
```

The CI workflow builds a bootable ISO, runs host-side unit tests, and boots the kernel in QEMU. A successful compiler run alone is not considered a successful kernel test: CI must observe the paging, heap, IDT, timer, memory-map and kernel markers on the serial console.

## Scope and limitations

This is a bootable kernel development milestone, not a daily-use operating system. It has no scheduler, userspace, filesystem, networking, USB, graphics, SMP, or production-grade memory manager yet. Hardware support and security hardening are future milestones. Physical hardware validation is separate from QEMU testing.

## Safety boundary

Development happens on the `nebula-kernel-lab` branch only. The existing NEBULA ISO workflow and stable OS branches are not modified by this kernel work. No migration occurs until the kernel passes documented VM tests and a separate compatibility review.
