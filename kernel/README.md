# DG NEBULA Kernel Lab

An experimental, original x86-64 kernel written in C and Assembly. It does **not** use or link the Linux or Android kernel. GRUB is used only as a temporary Multiboot2 bootloader; the kernel itself is our own code.

## Current milestone: v0.15 — BIOS and UEFI boot validation

- Boot on x86-64 through Multiboot2 and enter 64-bit long mode.
- Establish an initial identity map for the first 1 GiB using 2 MiB pages.
- Split 2 MiB mappings into 4 KiB page tables on demand.
- Provide 4 KiB map, unmap, and virtual-to-physical translation APIs.
- Keep the initial identity map intact around a modified page by restoring its original mapping after the self-test.
- Validate paging helpers with host unit tests and exercise live page-table changes in QEMU.
- Add contiguous multi-frame allocation to the physical memory manager.
- Replace the fixed BSS heap with PMM-backed regions that grow on demand.
- Preserve 16-byte allocation alignment and coalesce free blocks across adjacent physical regions.
- Validate multi-page allocation, heap expansion, writes and frees in host tests and QEMU.
- Retain the Multiboot2 memory-map parser, physical frame allocator, paging, IDT, timer, keyboard and shell.
- Add a fixed-size round-robin kernel scheduler driven by the PIT timer.
- Save and restore the complete 20-qword 64-bit interrupt context: 15 general-purpose registers plus RIP, CS, RFLAGS, RSP and SS.
- Build initial task frames with a valid kernel SS selector and SysV-compatible stack alignment; validate frame offsets with compile-time assertions.
- Build hybrid BIOS/UEFI bootable ISO media using GRUB's PC and EFI platform modules.
- Verify the ISO contains an EFI El Torito boot image and boot the kernel through OVMF UEFI firmware in QEMU.
- Exercise five seconds of PIT-preempted task execution in QEMU and require progress from both tasks.
- Create independent 16 KiB kernel stacks for two test tasks and verify both receive CPU time in QEMU.

The current paging implementation deliberately supports only the first 1 GiB identity-mapped address window. Page-table allocation is bounded; exhaustion is reported to the caller rather than overwriting memory. It uses a bounded pool of 16 page tables, is single-core and not thread-safe, and does not yet provide per-process address spaces, user-mode isolation, demand paging, swap, or process termination. The scheduler is single-core and uses a fixed task table; task functions must not return. The v0.11 heap grows from contiguous physical frames. Completely free regions are not yet returned to the PMM.

## Build locally (Ubuntu)

Install: `gcc binutils make nasm grub-pc-bin xorriso qemu-system-x86`

Then run:

```sh
make
make test
```

The CI workflow builds a hybrid BIOS/UEFI ISO, verifies its Multiboot2 header and EFI El Torito boot image, boots the kernel through OVMF UEFI firmware in QEMU, runs host-side unit tests and a BIOS-mode QEMU boot, and captures a virtual display screenshot using the QEMU SDL backend after the scheduler stress marker, then injects a keyboard character and verifies the keyboard marker. A successful compiler run alone is not considered a successful kernel test: CI must observe the paging, heap, IDT, timer, keyboard, scheduler-stress, memory-map and kernel markers on the serial console.

## Scope and limitations

This is a bootable kernel development milestone, not a daily-use operating system. It has no userspace, filesystem, networking, USB, graphics, SMP, or production-grade memory manager yet. Hardware support and security hardening are future milestones. UEFI firmware validation currently uses OVMF in QEMU. Physical hardware validation is still required before treating BIOS/UEFI support as verified on real PCs.

## Safety boundary

Development is isolated on `nebula-kernel-context-fix` and reviewed through PR #2. The stable OS branch remains unchanged. The existing NEBULA ISO workflow and stable OS branches are not modified by this kernel work. No migration occurs until the kernel passes documented VM tests and a separate compatibility review.
