# Changelog

## Unreleased — fix portrait display

- Removed a redundant `M5Cardputer.Display.setRotation(1)`. `M5Cardputer.begin()` already applies the landscape rotation, so the second call rotated the UI to portrait and clipped the 240×135 sprite.
- Image rebuilt by the release-refresh workflow: 1,096,496 bytes, SHA-256 `d0635ab2…3132`.

## Unreleased — participant build contains no key-escrow path

- `release/PocketChat-Cardputer-ADV.bin` rebuilt from the fixed sources: 1,096,512 bytes, SHA-256 `7774257e…7fc3` (superseded by the portrait fix below). The previous image (1,097,648 bytes, `254f6d2c…b205`) still contained the key-wrap path and is superseded.
- Added `.github/workflows/refresh-release.yml`: a manual workflow that rebuilds the image, validates it, and commits it to `release/` so the artifact never drifts from the sources.

- Moved `ecdhToAdmin()` and `sendAdminKeyEnvelope()` behind `#if POCKETCHAT_ADMIN` and gave the latter an inert participant stub, so a participant device can no longer wrap a private-room key for a moderator. Key verification of signed notices is unchanged.
- Added a CI guard that fails if key-wrapping symbols reappear in the participant preprocessor output.
- Documented the exact participant-build scope in `STATUS.md` and `SECURITY.md`.

## Unreleased — repository complete

- Participant firmware sources added: `src/main.cpp`, `src/i18n.h`, `src/moderator_public_key.h`.
- App-only binary added at `release/PocketChat-Cardputer-ADV.bin` — 1,097,648 bytes, SHA-256 `254f6d2c76c8b44f93ca59f28ceed4dc3449af49e3cff18e8db65b40edc4b205`.
- CI now builds the committed sources and gates the output on ESP32-S3 chip target, image checksum, and validation hash.
- Fixed CI image validation: `esptool` is installed as an importable module, and `image_info` (deprecated) replaced with `image-info`.
- Removed the placeholder `release/README.md` now that the real artifact is present.
- Documented the participant build's moderator-packet verification and room-key wrap in `STATUS.md`.

## Repository scaffolding

- Added CI (`.github/workflows/build.yml`): builds `cardputer-adv`, rejects merged/full-flash images, validates the output as an ESP32-S3 application image with a valid checksum, and uploads the app-only binary.
- Added `scripts/sync-release.sh` and `scripts/verify-release.sh` for refreshing `release/` from a build and gating merged images out of a release.
- Added issue templates, a pull request template, and `.gitignore` covering build output and secrets.
- Added `docs/INSTRUKCJA-PL.md` usage guide and `STATUS.md` tracking what is done and outstanding.
- Rewrote `GITHUB_SETUP.md` around the current remote, security settings, and CI verification.
- Documentation only — the participant firmware and its app-only binary are not part of this change.

## 2.4.0 — GitHub participant release

- Repository and PlatformIO target scoped to the PocketChat participant application.
- Default English UI with settings for English, Polish, German, Spanish, and French.
- Selectable US QWERTY, PL Programmer, DE QWERTZ, ES QWERTY, and FR AZERTY input maps, including an Fn accent layer and custom Latin glyph rendering.
- Improved Wi-Fi scan selection shortcuts.
- Recursive microSD browsing for Wi-Fi file transfers; single-file transfers up to 4 GiB−1, receiver PIN, and SHA-256 verification.
- Screen backlight idle timeout after 60 seconds.
- Expanded English/Polish documentation, GitHub setup, and M5Burner/M5Launcher publication checklist.
- Participant app-only binary rebuilt successfully; physical Cardputer-Adv validation remains outstanding.
