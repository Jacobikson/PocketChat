# Repository status

What this repository contains, and what is still outstanding.

_Last updated: 2026-11-28_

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
| App-only binary | `release/PocketChat-Cardputer-ADV.bin` — 1,097,648 bytes |

## Verified

The checked-in binary matches the participant build recorded in the project handoff:

- Size: 1,097,648 bytes
- SHA-256: `254f6d2c76c8b44f93ca59f28ceed4dc3449af49e3cff18e8db65b40edc4b205`
- `esptool image-info`: ESP32-S3, 5 segments, app-only layout, checksum `0xaf` valid, validation hash valid
- `scripts/verify-release.sh`: passes

CI builds the target from the committed sources and applies the same gate on every push that touches firmware sources.

## Security model: what the participant build contains

The participant source authenticates signed moderator notices and can wrap a private-room key for a moderator key exchange. That logic is intentionally present in the shared source, but in the participant build it is compiled out:

- `platformio.ini` builds with `-DPOCKETCHAT_ADMIN=0`, and `main.cpp` defaults `POCKETCHAT_ADMIN` to `0`.
- Everything that generates signatures, decrypts a wrapped key, or counts as a moderator panel sits behind `#if POCKETCHAT_ADMIN`, so none of it is compiled into this binary. Every such function has an inert fallback.
- No private key material is in this repository. `src/moderator_public_key.h` holds a public verification point only, and the private scalar it is paired with is referenced exclusively inside the `#if POCKETCHAT_ADMIN` blocks, so the participant build has no reference to it.
- What does remain in the binary, because it is outside the `#if` guard: verification of signed moderator packets (`verifyAdminData` and the `verify*` wrappers around `POCKETCHAT_ADMIN_PUBLIC_POINT`), and the room-key wrap routine `sendAdminKeyEnvelope()`, which triggers when a verified signed join packet arrives for a private room the device is in.

Operators publishing this app should be aware of that last point rather than assume the binary is purely a plain participant client. It is not described here as escrow or as a hidden feature — it is visible in `src/main.cpp` and gated on a signature from the matching private key.

## Outstanding

1. **Physical hardware validation** — all five UI languages, keyboard maps and the Fn accent layer, UTF-8 input and backspace, Wi-Fi and ESP-NOW chat, SD file transfer with SHA-256 check, screen sleep/wake.
2. **Release tag** — no tag exists. Needs the verified app-only `.bin`, `SHA256SUMS.txt`, and a cover image, after hardware testing.
3. **GitHub-side configuration** — private vulnerability reporting, `main` branch protection requiring the build check, repository description and topics.
4. **Store publication** — M5Burner catalogue submission has not been made.

## Not claimed

Physical tests have not been performed as part of this repository's history, and nothing has been published to M5Burner or M5Launcher catalogues.
