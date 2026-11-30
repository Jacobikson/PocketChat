# Repository status

What this repository contains, what has been tested, and what is still outstanding.

_Last updated: 2026-11-30_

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
| App-only binary | `release/PocketChat-Cardputer-ADV.bin` — 1,098,608 bytes |
| Release refresh | `.github/workflows/refresh-release.yml` — manual rebuild that commits the image to `release/refresh` and opens a PR (a ruleset forbids bot pushes to `main`) |

## Verified

The checked-in binary is the current build of these sources, produced by the release-refresh workflow and re-verified locally:

- Size: 1,098,608 bytes
- SHA-256: `46d9aa5a84a68ebfb14e91ee7203c85126af24791037df4cf685b24a469d6a8b`
- Built by the **Refresh release artifacts** workflow from the sources that exclude the key-wrap path and fix the display orientation and text input
- `esptool image-info`: ESP32-S3, 5 segments, app-only layout, checksum `0x5c` valid, validation hash valid
- `scripts/verify-release.sh`: passes

Earlier images are superseded: 1,098,752 bytes `3f815184…3608` (About screen reachable, but its labels fell back to English in German, Spanish and French — the `tr()` call sites kept the old English keys), 1,097,872 bytes `96d44c54…37cb` and 1,098,320 bytes `21e257dd…68b8` (About screen unreachable in the participant build — `case MODE_ABOUT` sat inside an admin-only `#if`, so the function was stripped as dead code), 1,096,528 bytes `b5aee8ae…b226` (2.4.0, hardware-tested, but without the About screen, the new themes or the classic-Cardputer work), 1,097,648 bytes `254f6d2c…b205` (matched the project handoff, but still contained the key-wrap path), 1,096,512 bytes `7774257e…7fc3` (key-wrap removed, but displayed portrait) and 1,096,496 bytes `d0635ab2…3132` (portrait fixed, but w/s/j/k swallowed). None of them correspond to the current sources; the `release/` directory always holds the only current image.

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

A Cardputer-Adv was flashed with the 2.4.0 image (1,096,528 bytes, `b5aee8ae…b226`) and exercised by the maintainer on 2026-11-29. Confirmed working:

- Display: landscape orientation, correct layout
- Chat text entry: all letters type correctly, including `w`, `s`, `j`, `k`
- General interface navigation and room use

The 2.5.0 image (1,098,608 bytes, `46d9aa5a…6a8b`) is built and validated but **not yet flashed**. Confirmed only by build and static checks:

- Seven themes compile and the theme index is range-clamped
- The About screen is reachable from Settings → `0` in the participant build, and the committed image contains its strings (`Jacobikson`, `MIT License`, the repository URL, `2.5.0`) — checked by reading the bytes, after an earlier build shipped without them
- `scripts/check-participant-build.sh` now fails if any participant screen stops being dispatched

### Not verified: classic Cardputer

The 2.5.0 work extends support to the classic (non-Adv) M5Stack Cardputer. It was developed **without access to that model**, so it is untested.

- The pinned `M5Cardputer` 1.1.1 selects `IOMatrixKeyboardReader` for `board_M5Cardputer` and `TCA8418KeyboardReader` for `board_M5CardputerADV` from `M5.getBoard()` at runtime; both classes ship in the library, so the same image should drive both models.
- Not known: whether the classic keyboard produces every character the layouts expect, whether the arrow-key remap (`;` `.` `,` `/`) behaves identically, and whether the boot config is right for that board.
- The detected board is printed at boot (`[PocketChat] board=… adv=0/1`); a report from a classic unit is the only way to close this.

Do not present the classic Cardputer as working until that happens. The About screen says the same thing to the user, in all five languages.

Not yet exercised, so not claimed:

- Two-device chat over ESP-NOW and over Wi-Fi LAN
- Private rooms with an invite code
- microSD file transfer with the receiver PIN and SHA-256 check
- All five UI languages and all five keyboard layouts end to end
- The Fn accent layer beyond the basic cases
- Screen sleep after 60 s and wake on keypress

## Outstanding

1. **2.5.0 on hardware** — flash the new image and confirm the About screen and the seven themes, then record it here.
2. **Two-device testing** — ESP-NOW and Wi-Fi LAN chat, private rooms, and file transfer all need a second Cardputer (or a second device running the same build).
3. **Remaining UI matrix** — every language and keyboard layout, the accent layer, sleep/wake.
4. **Publishing the release** — `v2.4.0` is a draft with no attachments and no tag. It needs the `.bin` and `SHA256SUMS.txt` uploaded, then `Publish release` to create the tag. The draft body still describes 2.4.0; it must be reissued as 2.5.0 once the new image is confirmed on hardware.
5. **Classic Cardputer confirmation** — see the section above; needs a unit.

`main` is protected by a ruleset requiring `cardputer-adv (app-only)`, with no bypass actors. The 2.5.x workflows were adjusted for it: the build check runs on every pull request, and `refresh-release.yml` ships artifacts through a `release/refresh` pull request instead of pushing to `main`. This was silently broken before — every refresh run failed at the commit step.

6. **GitHub-side configuration** — private vulnerability reporting, repository description and topics.
7. **Store publication** — M5Burner catalogue submission has not been made.

## Not claimed

Single-device testing has been done for 2.4.0; the 2.5.0 features, the classic Cardputer, the two-device features and the full language/keyboard matrix have not. Nothing has been published to the M5Burner or M5Launcher catalogues.
