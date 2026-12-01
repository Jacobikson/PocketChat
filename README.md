# PocketChat for M5Stack Cardputer

PocketChat is a standalone peer-to-peer chat app for the **M5Stack Cardputer** — both the classic model and the Cardputer-Adv. This repository builds and distributes the **participant application**.

> **Beta.** The current release, `2.6.0-beta.2`, is a pre-release. It adds LoRa, which has never carried a frame between two devices, and the 2.5.0 features have not been flashed either. If you want the last build that was confirmed on hardware, use `2.4.0`. How the beta works, what is unverified, and what becomes stable when: [docs/BETA.md](docs/BETA.md).

[Polska instrukcja](docs/INSTRUKCJA-PL.md) · [Polish README](README_PL.md) · [Beta programme](docs/BETA.md) · [Publishing guide](docs/PUBLISHING.md) · [Changelog](CHANGELOG.md)

## Features

- ESP-NOW chat and Wi-Fi LAN chat over UDP broadcast; no internet or central server required.
- **LoRa chat** with the optional [M5Stack Cap LoRa-1262](https://docs.m5stack.com/en/cap/Cap_LoRa-1262) (U214): long range, no router, no access point. Same rooms and message format as the other modes. **Untested on hardware** — see below.
- Three public rooms (`OGOLNY 1–3`) and invite-code private rooms with AES-GCM message encryption.
- Selectable interface language: English (default), Polski, Deutsch, Español, Français.
- Selectable input layout: US QWERTY, PL Programmer, DE QWERTZ, ES QWERTY, FR AZERTY. The layout follows the selected language, and **Fn + a letter** types that layout's accented character (Polish `ą`, `ć`, `ę`, `ł`, `ń`, `ó`, `ś`, `ź`, `ż`, German umlauts and `ß`, Spanish/French accents). The glyphs are drawn by the app, because the panel font stops at ASCII.
- Nickname, seven themes, history scrolling, saved Wi-Fi networks, and asynchronous Wi-Fi scanning. One shared layout (`src/ui.h`) draws every screen: a 22 px header, aligned rows, and a single dialog card.
- **About** screen (Settings → `0`) with the author, repository, version, licence and the hardware-support note.
- Wi-Fi file transfer: browse microSD folders, send one file at a time, receiver PIN, preserved subfolder paths, and SHA-256 integrity check.
- Idle power saving: the backlight turns off after 60 seconds; press any key to wake it.

## Screens

![Chat in English and Polish, the Daylight theme, Settings, Network and About](docs/img/screens-2.6.0-beta.2.png)

Chat (English, Polish, and the Daylight theme), Settings, Network and About. These are **layout renderings** produced by compiling the firmware's own `draw…()` functions against host stubs and writing their framebuffer to PNG — the same coordinates, font and palette the device uses, not a photograph of the panel. `tools/render_firmware.sh` regenerates them; the real panel is 240×135.

### Which file to flash

Two images are published, because the installers differ:

| Installer | File | Offset |
| --- | --- | --- |
| **M5Burner** / M5Stack catalogue | `PocketChat-Cardputer-ADV-merged.bin` | `0x0` |
| **M5Launcher** / `esptool` | `PocketChat-Cardputer-ADV.bin` | `0x10000` |

M5Burner writes a single file at `0x0`, so it needs the merged image — the one that contains the bootloader. Flashing the app-only image from `0x0` leaves the device without a bootloader and it will not start. That is how the 2.5.0 catalogue submission failed; it is fixed in `2.6.0-beta.3`.

## Hardware and transfer notes

- Optional LoRa cap: Cap LoRa-1262 (SX1262). It takes the SPI pins the microSD slot already uses (SCK/MOSI/MISO 40/14/39), with its own chip select on G5; the SD slot keeps G12, so both share one bus. **In LoRa mode file transfer is refused** — the mode cannot carry a file, and saying so is better than a transfer that never finishes.
- Target: M5Stack Cardputer and Cardputer-Adv (ESP32-S3). Both are driven by the same `cardputer-adv` build: the pinned `M5Cardputer` library picks its keyboard driver at runtime from `M5.getBoard()` — an IO-matrix keyboard on the classic model, a TCA8418 on the Adv — so no separate image is needed.
- **LoRa is untested on hardware.** One cap was available and no second LoRa device, so no frame has been received from a peer. What *is* verified: the driver compiles against the pinned RadioLib 6.6.0, the transport is reachable in the participant build, and the built image contains the band, queue and absent-cap strings. What is **not** verified: that the SX1262 comes up on a real cap, that the antenna switch is energised correctly, and that two devices can exchange a message.
- LoRa is a duty-cycle-limited band. EU868 allows **1%** transmission time, so a message carries roughly 130 ms of airtime at SF9 and the radio can send a handful per minute — not a real-time chat. PocketChat computes each frame's airtime, reserves it against a sliding-hour budget, and queues what does not fit; the chat screen shows the queue depth and the expected wait. Presence is slowed to one frame per ten minutes for the same reason.
- The band is a legal choice, not a preference: EU868 (the default, 868.1 MHz, 14 dBm) or US915. It is stored in flash and the active band is shown on screen. **Using EU868 outside Europe, or US915 inside it, is the operator's responsibility.** The cap also supports GNSS, which PocketChat does not use.
- **The classic Cardputer is untested.** Development hardware was a Cardputer-Adv only. The code path exists and is documented, but nobody has run it on the classic model. Treat it as unsupported until someone confirms it; the board actually detected is printed at boot on the serial port.
- Wi-Fi chat and file transfer need all devices on the same LAN/subnet, with client-to-client traffic allowed by the router.
- File transfer requires FAT32 microSD cards on both devices. `/files` navigates directories; transfers are single-file only, up to 4 GiB−1 byte. TCP transfers are **not end-to-end encrypted**. The receiver PIN is an acceptance check, not encryption.
- Regional layouts operate on the Cardputer's physical key output and provide an Fn accent layer. Verify the mappings on the target hardware before relying on them for critical text.
- Usage walkthrough and troubleshooting: [docs/INSTRUKCJA-PL.md](docs/INSTRUKCJA-PL.md).

## Repository status

Sources, build configuration, CI, and release artifacts are all in the repository. A fresh clone builds with `pio run -e cardputer-adv`, and `release/PocketChat-Cardputer-ADV.bin` is the app-only image (1,126,512 bytes, SHA-256 `b78b03d5…4445`) that passes ESP32-S3 validation and reports the version on the About screen. Rebuild and recommit it after any source change with the **Refresh release artifacts** workflow. Tested on physical hardware: the 2.4.0 image was flashed to a Cardputer-Adv and driven through the interface, chat and text entry, including the `w`/`s`/`j`/`k` and orientation fixes. The 2.5.0 additions — About screen and the new themes — and the whole of beta.2 have **not** been run on hardware yet, and the classic Cardputer has not been run at all. See [STATUS.md](STATUS.md) for the exact scope of what was exercised.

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
