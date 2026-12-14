# DG NEBULA Kernel Lab

An experimental, original x86-64 kernel written in C and Assembly. It does **not** use or link the Linux or Android kernel. GRUB is used only as a temporary Multiboot2 bootloader; the kernel itself is our own code.

## First milestone: v0.1

- Boot on x86-64 through Multiboot2.
- Transition from the bootloader's 32-bit protected mode into 64-bit long mode.
- Establish a minimal identity map for the first 1 GiB using 2 MiB pages.
- Initialize COM1 serial output and report a deterministic boot-success marker.
- Halt safely after reporting success.

## Build locally (Ubuntu)

Install: `gcc binutils make grub-pc-bin xorriso qemu-system-x86`

Then run:

```sh
make
make test
```

The CI workflow builds a bootable ISO and starts it in QEMU. A successful compiler run alone is not considered a successful kernel test: CI must observe `NEBULA_KERNEL_OK` on the serial console.

## Scope and limitations

This is a first bootable-kernel milestone, not a daily-use operating system. It has no scheduler, userspace, filesystem, networking, USB, graphics, SMP, or production-grade memory manager yet. The initial page map is deliberately minimal. Hardware support and security hardening are future milestones.

## Safety boundary

Development happens on the `nebula-kernel-lab` branch only. The existing NEBULA ISO workflow and stable OS branches are not modified by this kernel work. No migration occurs until the kernel passes documented VM tests and a separate compatibility review.
