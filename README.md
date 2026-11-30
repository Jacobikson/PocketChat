# PocketChat for M5Stack Cardputer

PocketChat is a standalone peer-to-peer chat app for the **M5Stack Cardputer** — both the classic model and the Cardputer-Adv. This repository builds and distributes the **participant application**.

[Polska instrukcja](docs/INSTRUKCJA-PL.md) · [Polish README](README_PL.md) · [Publishing guide](docs/PUBLISHING.md) · [Changelog](CHANGELOG.md)

## Features

- ESP-NOW chat and Wi-Fi LAN chat over UDP broadcast; no internet or central server required.
- Three public rooms (`OGOLNY 1–3`) and invite-code private rooms with AES-GCM message encryption.
- Selectable interface language: English (default), Polski, Deutsch, Español, Français.
- Selectable input layout: US QWERTY, PL Programmer, DE QWERTZ, ES QWERTY, FR AZERTY. Hold **Fn** while pressing a letter for the regional accented-character layer; the app renders the supported glyphs.
- Nickname, seven themes, history scrolling, saved Wi-Fi networks, and asynchronous Wi-Fi scanning.
- **About** screen (Settings → `0`) with the author, repository, version, licence and the hardware-support note.
- Wi-Fi file transfer: browse microSD folders, send one file at a time, receiver PIN, preserved subfolder paths, and SHA-256 integrity check.
- Idle power saving: the backlight turns off after 60 seconds; press any key to wake it.

## Screens

![About screen in four languages and three themes](docs/img/about-2.5.0.png)

The About screen, in English/Polish/German and the Midnight, Daylight and Ember themes. This is a **layout rendering** produced from the same coordinates and palette the firmware uses — not a photograph of the device. The real panel is 240×135.

## Hardware and transfer notes

- Target: M5Stack Cardputer and Cardputer-Adv (ESP32-S3). Both are driven by the same `cardputer-adv` build: the pinned `M5Cardputer` library picks its keyboard driver at runtime from `M5.getBoard()` — an IO-matrix keyboard on the classic model, a TCA8418 on the Adv — so no separate image is needed.
- **The classic Cardputer is untested.** Development hardware was a Cardputer-Adv only. The code path exists and is documented, but nobody has run it on the classic model. Treat it as unsupported until someone confirms it; the board actually detected is printed at boot on the serial port.
- Wi-Fi chat and file transfer need all devices on the same LAN/subnet, with client-to-client traffic allowed by the router.
- File transfer requires FAT32 microSD cards on both devices. `/files` navigates directories; transfers are single-file only, up to 4 GiB−1 byte. TCP transfers are **not end-to-end encrypted**. The receiver PIN is an acceptance check, not encryption.
- Regional layouts operate on the Cardputer's physical key output and provide an Fn accent layer. Verify the mappings on the target hardware before relying on them for critical text.
- Usage walkthrough and troubleshooting: [docs/INSTRUKCJA-PL.md](docs/INSTRUKCJA-PL.md).

## Repository status

Sources, build configuration, CI, and release artifacts are all in the repository. A fresh clone builds with `pio run -e cardputer-adv`, and `release/PocketChat-Cardputer-ADV.bin` is the app-only image (1,098,752 bytes, SHA-256 `3f815184…3608`) that passes ESP32-S3 validation. Rebuild and recommit it after any source change with the **Refresh release artifacts** workflow. Tested on physical hardware: the 2.4.0 image was flashed to a Cardputer-Adv and driven through the interface, chat and text entry, including the `w`/`s`/`j`/`k` and orientation fixes. The 2.5.0 additions — About screen and the new themes — have **not** been run on hardware yet, and the classic Cardputer has not been run at all. See [STATUS.md](STATUS.md) for the exact scope of what was exercised.

PocketChat is written by **Jacobikson**. MIT licensed, © 2026.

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

CI builds `cardputer-adv` from the committed sources and validates that the output is an app-only ESP32-S3 image with a valid checksum and validation hash. Physical testing is still required for Wi-Fi, SD transfers, screen sleep/wake, all five languages, keyboard layouts, and accented input before a tagged release. AP client isolation can block discovery and transfers.

See [SECURITY.md](SECURITY.md), [CONTRIBUTING.md](CONTRIBUTING.md), and [STATUS.md](STATUS.md).
