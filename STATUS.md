# Repository status

What this repository contains, what has been tested, and what is still outstanding.

_Last updated: 2026-11-29_

## Done

| Item | State |
| --- | --- |
| Licence | MIT (`LICENSE`) |
| Firmware sources | `src/main.cpp`, `src/i18n.h`, `src/moderator_public_key.h` |
| Participant documentation | `README.md`, `README_PL.md`, `docs/INSTRUKCJA-PL.md` |
| Publishing guide | `docs/PUBLISHING.md` — app-only rule, M5Launcher, M5Burner, checksums |
| Community/security docs | `SECURITY.md`, `CONTRIBUTING.md`, `CHANGELOG.md`, `GITHUB_SETUP.md` |
| Build configuration | `platformio.ini`, target `cardputer-adv`, 8 MB flash, app-only output |
| CI | `.github/workflows/build.yml` — builds, rejects merged images, validates ESP32-S3, uploads artifact |
| Issue/PR templates | `.github/ISSUE_TEMPLATE/`, `.github/pull_request_template.md` |
| Release tooling | `scripts/sync-release.sh`, `scripts/verify-release.sh` |
| App-only binary | `release/PocketChat-Cardputer-ADV.bin` — 1,096,528 bytes |
| Release refresh | `.github/workflows/refresh-release.yml` — manual rebuild that commits the image |

## Verified

The checked-in binary is the current build of these sources, produced by the release-refresh workflow and re-verified locally:

- Size: 1,096,528 bytes
- SHA-256: `b5aee8ae424f487e4cb17d79ce0d7535c91cb4e197513587c89035e3ad6fb226`
- Built by the **Refresh release artifacts** workflow from the sources that exclude the key-wrap path and fix the display orientation and text input
- `esptool image-info`: ESP32-S3, 5 segments, app-only layout, checksum `0xaf` valid, validation hash valid
- `scripts/verify-release.sh`: passes

Earlier images are superseded: 1,097,648 bytes `254f6d2c…b205` (matched the project handoff, but still contained the key-wrap path), 1,096,512 bytes `7774257e…7fc3` (key-wrap removed, but displayed portrait) and 1,096,496 bytes `d0635ab2…3132` (portrait fixed, but w/s/j/k swallowed). None of them correspond to the current sources; the `release/` directory always holds the only current image.

CI builds the target from the committed sources and applies the same gate on every push that touches firmware sources.

## Security model: what the participant build contains

`platformio.ini` builds with `-DPOCKETCHAT_ADMIN=0`, and `main.cpp` defaults `POCKETCHAT_ADMIN` to `0`.

**Not compiled into the participant image** (all behind `#if POCKETCHAT_ADMIN`):

- key-signing routines (`signAdminData` and the `signAdmin*` wrappers)
- `ecdhToAdmin()`, the ECDH routine that derived a wrap key against the moderator public point
- `sendAdminKeyEnvelope()`, which encrypted the private-room key to the moderator
- `decryptAdminKey()`, the moderator-side unwrap
- the moderator panel and its screens

`sendAdminKeyEnvelope()` keeps an inert participant stub (`return false;`) so the call site stays shared; it cannot produce a packet.

**Compiled into the participant image** (deliberately, outside the guard):

- `src/moderator_public_key.h`, a public verification point only
- `verifyAdminData()` and the `verifyAdmin*` wrappers, so a participant can check that a moderator notice is authentic
- signed notice rendering, which shows such notices with a distinct label

No private key material is in this repository. The private scalar paired with the public point is referenced only inside `#if POCKETCHAT_ADMIN` blocks, so the participant build contains no reference to it.

Net effect: the participant build verifies moderator notices but cannot send, sign, or disclose a private-room key.

## Tested on hardware

A Cardputer-Adv was flashed with the current image and exercised by the maintainer on 2026-11-29. Confirmed working:

- Display: landscape orientation, correct layout
- Chat text entry: all letters type correctly, including `w`, `s`, `j`, `k`
- General interface navigation and room use

Not yet exercised, so not claimed:

- Two-device chat over ESP-NOW and over Wi-Fi LAN
- Private rooms with an invite code
- microSD file transfer with the receiver PIN and SHA-256 check
- All five UI languages and all five keyboard layouts end to end
- The Fn accent layer beyond the basic cases
- Screen sleep after 60 s and wake on keypress

## Outstanding

1. **Two-device testing** — ESP-NOW and Wi-Fi LAN chat, private rooms, and file transfer all need a second Cardputer (or a second device running the same build).
2. **Remaining UI matrix** — every language and keyboard layout, the accent layer, sleep/wake.
3. **Publishing the release** — `v2.4.0` is a draft with no attachments and no tag. It needs the `.bin` and `SHA256SUMS.txt` uploaded, then `Publish release` to create the tag.
4. **GitHub-side configuration** — private vulnerability reporting, `main` branch protection requiring the build check, repository description and topics.
5. **Store publication** — M5Burner catalogue submission has not been made.

## Not claimed

Single-device testing has been done; the two-device features and the full language/keyboard matrix have not. Nothing has been published to the M5Burner or M5Launcher catalogues.
