# PocketChat for M5Stack Cardputer-Adv

PocketChat is a standalone peer-to-peer chat app for **M5Stack Cardputer-Adv**. This repository builds and distributes the **participant application**.

[Polska instrukcja](docs/INSTRUKCJA-PL.md) · [Polish README](README_PL.md) · [Publishing guide](docs/PUBLISHING.md) · [Changelog](CHANGELOG.md)

## Features

- ESP-NOW chat and Wi-Fi LAN chat over UDP broadcast; no internet or central server required.
- Three public rooms (`OGOLNY 1–3`) and invite-code private rooms with AES-GCM message encryption.
- Selectable interface language: English (default), Polski, Deutsch, Español, Français.
- Selectable input layout: US QWERTY, PL Programmer, DE QWERTZ, ES QWERTY, FR AZERTY. Hold **Fn** while pressing a letter for the regional accented-character layer; the app renders the supported glyphs.
- Nickname, themes, history scrolling, saved Wi-Fi networks, and asynchronous Wi-Fi scanning.
- Wi-Fi file transfer: browse microSD folders, send one file at a time, receiver PIN, preserved subfolder paths, and SHA-256 integrity check.
- Idle power saving: the backlight turns off after 60 seconds; press any key to wake it.

## Hardware and transfer notes

- Target: M5Stack Cardputer-Adv (ESP32-S3).
- Wi-Fi chat and file transfer need all devices on the same LAN/subnet, with client-to-client traffic allowed by the router.
- File transfer requires FAT32 microSD cards on both devices. `/files` navigates directories; transfers are single-file only, up to 4 GiB−1 byte. TCP transfers are **not end-to-end encrypted**. The receiver PIN is an acceptance check, not encryption.
- Regional layouts operate on the Cardputer's physical key output and provide an Fn accent layer. Verify the mappings on the target hardware before relying on them for critical text.
- Usage walkthrough and troubleshooting: [docs/INSTRUKCJA-PL.md](docs/INSTRUKCJA-PL.md).

## Repository status

The documentation, build configuration, CI workflow, and release tooling are in place. The participant firmware sources (`src/`) and the built app-only binary (`release/PocketChat-Cardputer-ADV.bin`) are **not committed yet**, so a fresh clone cannot build or install the app. See [STATUS.md](STATUS.md) for exactly what is done and what is outstanding.

## Build

Install PlatformIO Core, then build the participant target:

```sh
pio run -e cardputer-adv
```

The M5Launcher **app-only** binary is generated at `.pio/build/cardputer-adv/firmware.bin`. Do **not** use a merged/full-flash image as an M5Launcher app.

To refresh the checked-in release artifacts and validate them:

```sh
scripts/sync-release.sh
```

## Install

Copy the app-only `.bin` from a release to the Cardputer's M5Launcher SD card and launch it from M5Launcher. Configure ESP-NOW or Wi-Fi in the app. See [docs/PUBLISHING.md](docs/PUBLISHING.md) for M5Launcher and M5Burner details.

## Build/test status

CI builds `cardputer-adv` and validates that the output is an app-only ESP32-S3 image with a valid checksum. Physical testing is still required for Wi-Fi, SD transfers, screen sleep/wake, all five languages, keyboard layouts, and accented input before an official release. AP client isolation can block discovery and transfers.

See [SECURITY.md](SECURITY.md), [CONTRIBUTING.md](CONTRIBUTING.md), and [STATUS.md](STATUS.md).
