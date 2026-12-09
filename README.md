# DG OS 1.0 – NEBULA

A Debian-based desktop operating system project for x86-64 PCs.

## Desktop configuration
- Debian GNU/Linux 13 (Trixie), amd64
- KDE Plasma desktop and X.Org display server
- SDDM graphical login manager; graphical.target configured as the default boot target
- Dark navy theme direction with cyan/blue visual identity
- Slovak and English locales and keyboard layouts
- Hybrid live ISO build with legacy BIOS boot files; UEFI boot must be validated separately
- Networking, Bluetooth, browser, file manager, terminal and system tools

## Build validation
The ISO workflow verifies that the required desktop packages (X.Org, Plasma, SDDM, Dolphin, Konsole and NetworkManager) are installed in the image build environment. A chroot hook configures SDDM and the graphical systemd target and fails the build if required packages are missing.

A successful package/configuration check is not the same as a successful first boot. The ISO still requires testing in a virtual machine and on target PCs for login, desktop startup, graphics, networking, sound, suspend/resume and hardware compatibility.

## Build in GitHub
1. Open the **Actions** tab.
2. Select **Build DG OS NEBULA V2 ISO**.
3. Choose **Run workflow**, or push a change to the `nebula-v2-debian` branch.
4. Download the `dg-os-nebula-v2-iso` artifact when the workflow finishes.

## Important
- Back up personal data before installing any operating system.
- Calamares packages are included, but the installer profile and partitioning flow still need validation.
- BIOS boot assets are prepared by the workflow. UEFI boot support is not certified yet.
- This project is not affiliated with Debian or KDE.
