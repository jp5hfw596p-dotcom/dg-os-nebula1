# DG OS 1.0 – NEBULA

A Debian-based desktop operating system project for x86-64 PCs.

## Initial build target
- Debian GNU/Linux 13 (Trixie), amd64
- KDE Plasma desktop
- Dark navy theme with cyan/blue visual identity
- Slovak and English locales and keyboard layouts
- Hybrid live ISO target for UEFI and legacy BIOS
- Networking, Bluetooth, browser, file manager, terminal and system tools

## Build status
This is the initial engineering configuration. The first ISO build is experimental and is not yet certified for installation or hardware compatibility. It must be tested in a virtual machine and on target PCs before release.

## Build in GitHub
1. Open the **Actions** tab.
2. Select **Build DG OS NEBULA ISO**.
3. Choose **Run workflow**, or push a change to the main branch.
4. Download the `dg-os-nebula-iso` artifact when the workflow finishes.

## Important
- Back up personal data before installing any operating system.
- Calamares is included as an installer package, but its installation profile and partitioning flow still need validation.
- This project is not affiliated with Debian or KDE.
