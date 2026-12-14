# DG NEBULA Kernel Lab

An experimental, original x86-64 kernel written in C and Assembly. It does **not** use or link the Linux or Android kernel. GRUB is used only as a temporary Multiboot2 bootloader; the kernel itself is our own code.

## Current milestone: v0.4

- Boot on x86-64 through Multiboot2 and enter 64-bit long mode.
- Establish a minimal identity map for the first 1 GiB using 2 MiB pages.
- Parse and validate the Multiboot2 memory map.
- Install a 256-entry Interrupt Descriptor Table (IDT).
- Remap the legacy PIC and install interrupt stubs for IRQ0 and IRQ1.
- Configure the PIT to generate 100 timer interrupts per second.
- Enable the first PS/2 keyboard port and install a keyboard IRQ handler.
- Verify timer interrupts and required boot markers in QEMU serial output.

The keyboard IRQ path is installed and initialized; a real physical keyboard and broader hardware compatibility still require separate testing.

## Build locally (Ubuntu)

Install: `gcc binutils make nasm grub-pc-bin xorriso qemu-system-x86`

Then run:

```sh
make
make test
```

The CI workflow builds a bootable ISO and starts it in QEMU. A successful compiler run alone is not considered a successful kernel test: CI must observe the IDT, timer, memory-map and kernel markers on the serial console.

## Scope and limitations

This is a bootable kernel development milestone, not a daily-use operating system. It has no scheduler, userspace, filesystem, networking, USB, graphics, SMP, or production-grade memory manager yet. The initial page map is deliberately minimal. Hardware support and security hardening are future milestones.

## Safety boundary

Development happens on the `nebula-kernel-lab` branch only. The existing NEBULA ISO workflow and stable OS branches are not modified by this kernel work. No migration occurs until the kernel passes documented VM tests and a separate compatibility review.
