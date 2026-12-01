# Repository status

What this repository contains, what has been tested, and what is still outstanding.

_Last updated: 2026-12-01_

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
| App-only binary | `release/PocketChat-Cardputer-ADV.bin` — 1,125,440 bytes |
| Release refresh | `.github/workflows/refresh-release.yml` — manual rebuild that commits the image to `release/refresh` and opens a PR (a ruleset forbids bot pushes to `main`) |

## Verified

The checked-in binary is the current build of these sources, produced by the release-refresh workflow and re-verified locally:

- Size: 1,125,440 bytes
- SHA-256: `5e03ba34313d8d039dd6736eba902efeb84067c2ca7b7a3f5e04a3a455c10cd3`
- Built by the **Refresh release artifacts** workflow from the sources that exclude the key-wrap path and fix the display orientation and text input
- `esptool image-info`: ESP32-S3, 5 segments, app-only layout, checksum valid, validation hash valid
- `scripts/verify-release.sh`: passes

Earlier images are superseded: 1,098,608 bytes `46d9aa5a…6a8b` (2.5.0, hardware-untested, before LoRa), 1,098,752 bytes `3f815184…3608` (About screen reachable, but its labels fell back to English in German, Spanish and French — the `tr()` call sites kept the old English keys), 1,097,872 bytes `96d44c54…37cb` and 1,098,320 bytes `21e257dd…68b8` (About screen unreachable in the participant build — `case MODE_ABOUT` sat inside an admin-only `#if`, so the function was stripped as dead code), 1,096,528 bytes `b5aee8ae…b226` (2.4.0, hardware-tested, but without the About screen, the new themes or the classic-Cardputer work), 1,097,648 bytes `254f6d2c…b205` (matched the project handoff, but still contained the key-wrap path), 1,096,512 bytes `7774257e…7fc3` (key-wrap removed, but displayed portrait) and 1,096,496 bytes `d0635ab2…3132` (portrait fixed, but w/s/j/k swallowed). None of them correspond to the current sources; the `release/` directory always holds the only current image.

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

The current code is **`2.6.0-beta.3`** — accented letters plus the redesigned interface on top of beta.1 — see `docs/BETA.md`. `2.6.0-beta.1` (1,125,440 bytes, `5e03ba34…0cd3`) is published as a pre-release and reports `v2.6.0-beta.1 / BETA` on the About screen. Neither has been flashed, nor were the 2.5.0 features (1,098,608 bytes, `46d9aa5a…6a8b`). Confirmed only by build and static checks:

- The text layer has host-side tests: `tools/test_glyphs.sh` checks that all 53 accented glyphs exist, fit the five-column cell, are drawn in the colour they were given, and advance 6 px; `tools/gen_glyphs.py --check` fails if `src/glyphs.h` drifts from its generator
- Every screen can be rendered from the real `src/main.cpp` by `tools/render_firmware.sh` (a host g++ build against `tools/stubs/`), and the PNGs were inspected in English and Polish, in two themes
- The real sources still pass `gcc -fsyntax-only` and `scripts/check-participant-build.sh`

- Seven themes compile and the theme index is range-clamped
- The About screen is reachable from Settings → `0` in the participant build, and the committed image contains its strings (`Jacobikson`, `MIT License`, the repository URL, the version string) — checked by reading the bytes, after an earlier build shipped without them
- `scripts/check-participant-build.sh` now fails if any participant screen stops being dispatched

### Not verified: LoRa

The LoRa transport targets the M5Stack Cap LoRa-1262 (SX1262). One cap was available and there was no second LoRa device, so this is the least-tested feature in the repository.

Verified by build and static inspection only:

- `src/lora.cpp` compiles against the pinned RadioLib 6.6.0.
- The transport is reachable in the participant build: `sendRawPacket` dispatches to `lora::enqueue`, `loop()` calls `lora::poll`. `check-participant-build.sh` fails if either call disappears.
- The built image (1,125,440 bytes) contains `EU868`, `US915`, `Queued`, `Cap LoRa`, `LoRa cap not detected`, `Change band`.

**Not** verified — anyone testing this should start here:

- that the SX1262 initialises on a real cap at all (SPI wiring, BUSY handling, the `tcxoVoltage 0` choice);
- that P0 of the PI4IOE5V6408 at 0x43 actually energises the antenna switch;
- that two devices exchange a frame, and that the room filter and AES-GCM path behave as they do on the other transports;
- that the duty-cycle accounting matches real airtime;
- that the shared SPI bus survives SD and LoRa use in the same session (file transfer is refused in LoRa mode, but the SD card still mounts at boot).

Two-device LoRa testing is added to the outstanding list below.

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

1. **A classic Cardputer, above all else** — flash 2.6.0-beta.3 and report the two boot lines (`[PocketChat] board=… adv=…`, `[PocketChat] keyboard=…`). That is the only thing that closes M5Stack's report. Then: flash on a Cardputer-Adv with the Cap LoRa-1262 fitted and confirm the radio initialises, then record it here. This also covers the 2.5.0 items if they are flashed together. This confirmation is what promotes the beta to stable `2.6.0`; nothing else does, and no date is promised. For the M5Stack catalogue, the specific question is whether `release/PocketChat-Cardputer-ADV-merged.bin` flashed at `0x0` on a blank device boots — that is the file the 2.5.0 rejection was about.
2. **Two LoRa devices** — the only way to close the LoRa feature. One cap is not enough: a second Cardputer with a cap, or any LoRa peer speaking the same framing.
3. **Two-device testing** — ESP-NOW and Wi-Fi LAN chat, private rooms, and file transfer all need a second Cardputer (or a second device running the same build).
4. **Remaining UI matrix** — every language and keyboard layout, the accent layer, sleep/wake.
5. **Publishing the betas** — beta.2 published; beta.3 adds a keyboard-driver fallback for the classic Cardputer and publishes the merged image M5Burner needs. M5Stack's comment on the 2.5.0 catalogue submission was that the image did not run on a **classic Cardputer**; beta.2 misread it as a packaging failure and said so in public, which is corrected in `CHANGELOG.md`. The real cause is still unconfirmed — see the serial-log question in `docs/RELEASE-NOTES-2.6.0-beta.3-EN.md`. `v2.6.0-beta.2` is published as a pre-release with both files attached (1,126,512 bytes; the asset digest `sha256:b78b03d5…4445` matches `SHA256SUMS.txt`), and `v2.5.0` keeps the "Latest" badge. The image was rebuilt by **Refresh release artifacts** from the merged commit and merged through the `release/refresh` pull request, so the binary matches the sources it claims to be built from.
 `v2.6.0-beta.1` is published as a pre-release with both files attached (1,125,440 bytes; the GitHub asset digest `sha256:5e03ba34…0cd3` matches `SHA256SUMS.txt`), and `v2.5.0` keeps the "Latest" badge. Assets went up through `.github/workflows/attach-release-assets.yml`, because `gh release upload` fails with EOF on `uploads.github.com` from here and from CI. The next release can use the same workflow.
6. **Beta feedback channel** — Discussions is enabled. One step left, and it needs the repository owner: post the thread and pin it. `createDiscussion` is refused to the integration ("Resource not accessible by integration"), the same way `has_discussions` was, so the text is ready in [`docs/BETA-REPORTS-POST.md`](docs/BETA-REPORTS-POST.md) — paste it into Discussions → General, pin it, done.
7. **Classic Cardputer confirmation** — see the section above; needs a unit.
8. **GitHub-side configuration** — private vulnerability reporting, repository description and topics.
9. **Store publication** — M5Burner catalogue submission has not been made.

`main` is protected by a ruleset requiring `cardputer-adv (app-only)`, with no bypass actors. The 2.5.x workflows were adjusted for it: the build check runs on every pull request, and `refresh-release.yml` ships artifacts through a `release/refresh` pull request instead of pushing to `main`. This was silently broken before — every refresh run failed at the commit step.

## Not claimed

Single-device testing has been done for 2.4.0 only. The 2.5.0 features, LoRa, the classic Cardputer, the two-device features and the full language/keyboard matrix have not been tested. Nothing has been published to the M5Burner or M5Launcher catalogues.
