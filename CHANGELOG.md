# Changelog

## Unreleased — repository scaffolding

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
