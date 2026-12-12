# NEBULA Ubuntu 24.04 build overlay

This directory is the isolated Ubuntu Noble build configuration. It does not replace the preserved Debian Trixie configuration under `config/`.

- Base: Ubuntu 24.04 LTS (Noble), amd64.
- Kernel: Ubuntu `linux-generic` metapackage.
- Live boot: Ubuntu Casper.
- Desktop: KDE Plasma + SDDM.
- Installer: upstream Linux Mint `live-installer`, built from the pinned source revision by the dedicated GitHub Actions workflow.
- NEBULA artwork and desktop assets are copied from the existing `config/includes.chroot` overlay at build time.

The ISO is not considered release-ready until BIOS/UEFI boot, the real installer GUI, and a complete installation to a disposable QEMU disk have passed.
