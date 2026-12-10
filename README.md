# DG OS NEBULA v2.0

A Debian-based desktop operating system project for x86-64 PCs.

## Desktop configuration
- Debian GNU/Linux 13 (Trixie), amd64
- KDE Plasma desktop and X.Org display server
- SDDM graphical login manager; graphical.target configured as the default boot target
- Dark navy theme direction with cyan/blue visual identity
- Slovak and English locales and keyboard layouts
- Hybrid live ISO configured with Syslinux BIOS and GRUB EFI bootloaders
- Debian security and updates repositories enabled during image construction
- Calamares installer with Debian's packaged installer profile
- Networking, Bluetooth, browser, file manager, terminal and system tools

## Live session login\n- Username: `nebula`\n- Password: `nebula`\n- These credentials are for the disposable live ISO session only. The installed system should be configured with a separate personal account.\n- Automatic login is disabled so the branded NEBULA SDDM login screen is shown at startup.\n\n## Build validation
The GitHub Actions workflow builds the ISO and checks the desktop packages, SDDM configuration, Calamares executable and settings profile, live kernel and initrd, and both BIOS and UEFI El Torito boot entries. The workflow fails if any of these required build-time checks fail.

A successful image build and boot-entry inspection do not replace a real boot test. The ISO still needs testing in a UEFI and legacy-BIOS virtual machine and on target PCs for login, desktop startup, graphics, networking, sound, suspend/resume and hardware compatibility. Calamares' complete install and partitioning flow must also be exercised on a disposable virtual disk before recommending installation on a real PC.

## Build in GitHub
1. Open the **Actions** tab.
2. Select **Build DG OS NEBULA V2 ISO**.
3. Choose **Run workflow**, or push a change to the `nebula-v2-debian` or `nebula-v2-login-fix` branch.
4. Download the `dg-os-nebula-v2-iso` artifact when the workflow finishes.

## Important
- Back up personal data before installing any operating system.
- Secure Boot is requested in automatic mode; its actual presence is validated by the boot image build but must still be tested on hardware.
- Do not install on a computer containing important data until the installer has been tested on a disposable virtual disk.
- This project is not affiliated with Debian or KDE.
