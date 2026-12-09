# DG OS NEBULA — Android Edition (Redmi 5A)

Status: planning / source-audit stage. No flashable ROM is produced by this document.

## Target device

- Commercial name: Xiaomi Redmi 5A
- Device codename: `riva`
- SoC: Qualcomm Snapdragon 425 (MSM8917)
- GPU: Adreno 308
- Display: 720 × 1280
- Known memory/storage configurations: 2 GB RAM / 16 GB storage and 3 GB RAM / 32 GB storage.

The ROM target is specifically `riva`. Do not treat it as a universal ROM for all Xiaomi phones or for Redmi 4A (`rolex`).

## Proposed software baseline

Initial candidate: LineageOS 20 (Android 13), subject to a fresh source and buildability audit.

Reason: community build material exists for Redmi 5A and LineageOS 20. This is not an official support guarantee. The LineageOS device page identifies the device as no longer maintained, so all device trees, kernel sources, proprietary blobs, recovery compatibility and build instructions must be checked before attempting a build.

## Architecture

1. Upstream Android/LineageOS base.
2. Redmi 5A device configuration (`riva`).
3. Compatible kernel and required vendor/proprietary components.
4. DG OS NEBULA branding and system UI customizations.
5. Build, static checks, boot/recovery testing, then hardware validation.

## Planned NEBULA layer

- NEBULA boot animation and boot branding.
- Dark navy / cyan theme.
- Lightweight home screen and icon set.
- Custom wallpaper, sounds and product identity.
- Optional system apps only after performance and licensing review.

Keep the first build lightweight. Do not promise that every Android feature works until it has been tested on the physical device.

## Universal configuration policy

One device-targeted build may support the known Redmi 5A RAM/storage variants, provided the verified device tree supports them. Runtime memory tuning may adapt to available RAM. Storage capacity is not a separate ROM target.

This does **not** mean one ROM can safely run on unrelated devices.

## Build and validation requirements

- Use a reproducible Linux build environment with adequate RAM and disk space.
- Pin exact source repositories, branches and commit hashes in a manifest before building.
- Audit licenses for all reused source and proprietary components.
- Verify boot image layout, partition map, recovery and bootloader requirements.
- Build a debug/test image first; do not distribute it as stable.
- Test boot, display, touch, Wi-Fi, Bluetooth, audio, cameras, mobile network, GPS, sensors, charging, USB, suspend/resume and encryption where supported.
- Keep a verified stock firmware package and recovery path before any device flashing.
- Never flash an image built for `rolex` onto `riva`, or vice versa, unless the exact image explicitly supports both and this has been proven.

## Current known risks

- Redmi 5A is an old, no-longer-maintained device in the official LineageOS device listing.
- Community sources may be stale, incomplete or mutually incompatible.
- Proprietary vendor blobs and kernel compatibility can prevent a successful Android 13 build.
- A successful compilation does not prove that the ROM boots or that hardware features work.
- Bootloader unlock and flashing may erase user data or brick the device if the wrong image is used.

## Research references

- Official LineageOS device page: https://wiki.lineageos.org/devices/Mi8917/
- Community Redmi 5A device tree: https://github.com/Riva-Development/android_device_xiaomi_riva
- Shared Redmi 4A/5A device tree (legacy): https://github.com/redmidevs/android_device_xiaomi_rolex
- Community LineageOS 20 build guide: https://github.com/rigaz29/riva-lineageos-guide

These references are starting points for an audit, not an endorsement or guarantee that their contents build together.

## Next engineering milestone

Complete a source audit and write a pinned local manifest. Only after the audit should the project add build scripts or CI workflows. No installable ZIP/IMG should be advertised until a reproducible build and device tests pass.
