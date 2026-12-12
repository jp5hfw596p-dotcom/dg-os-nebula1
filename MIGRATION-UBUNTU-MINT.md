# NEBULA Ubuntu / Linux Mint installer migration

## Isolation
This migration is developed only on `nebula-ubuntu-mint-installer`, branched from the preserved `nebula-linuxmint-experiment` snapshot. Do not push to `nebula-v2-login-fix` or `nebula-linuxmint-experiment`.

## Target
- Ubuntu 24.04 LTS (Noble) amd64 base.
- Preserve the NEBULA visual identity and assets: wallpaper, logo, boot sound, SDDM theme, Plasma desktop configuration and theme files.
- Preserve the Live account and its existing login behavior; do not silently enable autologin.
- Use the Linux Mint graphical installer only if its Noble-compatible package and installation backend can be installed and verified. Do not relabel Calamares as the Mint installer.
- Keep disk selection and username mandatory.
- Require a minimum of one password character. Do not impose a special-character requirement; an ordinary simple password must be accepted. Empty passwords are not supported.

## Migration constraints
The existing build is a Debian live-build image using Debian live-boot, Debian package names, Debian Calamares integration, and Debian-specific installer wrappers. Changing the distribution string or replacing a package list is not a valid Ubuntu port.

The Ubuntu image must use Ubuntu's supported live boot/initramfs and bootloader layout. The Mint installer must be installed from a trusted, signed Linux Mint repository compatible with Ubuntu 24.04, with its dependencies and installation target configured for the intended NEBULA desktop. If this installer cannot correctly install a Plasma-based NEBULA target, stop and report the incompatibility rather than shipping a broken or misleading installer.

## Required validation before release
1. Build the ISO from this branch only.
2. Inspect the ISO filesystem and confirm Ubuntu 24.04 userspace and kernel packages.
3. Boot BIOS and UEFI in QEMU using disposable qcow2 target disks.
4. Verify the NEBULA Live login and desktop independently of OCR alone.
5. Launch the actual Mint installer executable and verify its real first screen/window, not generic text.
6. Verify disk selection and username are present and a one-character password is accepted while an empty password is rejected.
7. Complete an installation to the disposable qcow2 disk, reboot that VM, and verify the installed system boots and login works.
8. Preserve screenshots, serial logs, installer logs, and checksums as workflow artifacts.

## Data safety
Never attach a host disk or use a physical disk in automated tests. Never run destructive installation tests against anything other than a newly created disposable virtual disk. Any test that could affect a real disk must stop for explicit user approval.
