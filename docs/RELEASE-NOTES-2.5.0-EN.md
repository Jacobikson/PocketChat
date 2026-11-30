# PocketChat 2.5.0

A participant-app update: an **About** screen, seven themes, and support for the classic Cardputer.

Polish version: [`docs/RELEASE-NOTES-2.5.0.md`](RELEASE-NOTES-2.5.0.md).

## What's new

### 1. Classic Cardputer

The same image now covers **both** the classic M5Stack Cardputer and the Cardputer-Adv. The `M5Cardputer` library detects the board at boot and picks the matching keyboard driver — an IO matrix on the classic model, a TCA8418 on the Adv. There is no separate download: `PocketChat-Cardputer-ADV.bin` is the right image for either device.

**This is not verified.** All development and every test happened on a Cardputer-Adv; no classic unit was available. The support exists in the code and is documented, but nobody has run it on that hardware. Specifically unknown:

- whether the classic keyboard produces every character the layouts expect,
- whether the arrow-key remap (`;` `.` `,` `/`) behaves the same way,
- whether the boot configuration is right for that board.

The detected board is printed to the serial port at startup (`[PocketChat] board=… adv=0/1`). A report from a classic device is the only way to settle this.

### 2. Seven themes

`MIDNIGHT`, `VIOLET` and `FOREST` are joined by `EMBER`, `OCEAN`, `TERMINAL` and a light theme, `DAYLIGHT`. Press `4` in settings to cycle; the choice is remembered.

`DAYLIGHT` is the first light theme. The normal-text colour became a palette entry, so on a light background the interface draws dark ink instead of white letters on near-white.

### 3. About screen

Settings → `0`. Shows the author (**Jacobikson**), the repository address, the version, the MIT licence and which hardware is supported — including the note that the classic Cardputer is untested. All labels are translated into the five interface languages. Closes with TAB or ENTER.

## Image

| Field | Value |
| --- | --- |
| File | `PocketChat-Cardputer-ADV.bin` (app-only) |
| Size | 1,098,608 bytes |
| SHA-256 | `46d9aa5a84a68ebfb14e91ee7203c85126af24791037df4cf685b24a469d6a8b` |

Built and validated by CI (participant boundary check, app-only ESP32-S3 image check, checksum and validation hash in `esptool image-info`). Verified in the image bytes themselves: it contains the About screen strings (`Jacobikson`, `MIT License`, the repository URL, `2.5.0`).

**It has not been run on hardware yet** — the About screen and the new themes still need a flash and a confirmation.

> Earlier 2.5.0 builds shipped with the About screen unreachable in the participant build (`case MODE_ABOUT` had landed inside an admin-only block, so the function was stripped as dead code), and one of them had labels falling back to English in German, Spanish and French. This image fixes both; see `CHANGELOG.md` for the details.

## Unchanged

The code behind text entry (including `w`/`s`/`j`/`k`), landscape orientation, history scrolling with **Fn** + `;` / `.`, the ESP-NOW and Wi-Fi LAN modes, private rooms and file transfer is the 2.4.0 code. 2.4.0 was the build that ran on hardware; this one has not, so "unchanged" here means "not touched", not "observed again".

## Licence

MIT, © 2026 Jacobikson.
