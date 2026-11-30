# Changelog

## 2.5.0 — About, themes, classic Cardputer

- **About screen** — Settings → `0`. Shows the author (Jacobikson), repository, version, MIT licence, and the hardware-support note. Translated into all five languages. Closes with TAB or ENTER.
- **Seven themes** — `MIDNIGHT`, `VIOLET`, `FOREST` (existing), plus `EMBER`, `OCEAN`, `TERMINAL`, and `DAYLIGHT`, a light theme. A single `THEME_COUNT` constant now drives the table, the cycle key and the clamped load, so the old hard-coded `% 3` cannot drift out of sync again. The normal-text colour became a palette entry: on `DAYLIGHT` it flips to dark ink instead of drawing white on near-white.
- **Classic Cardputer** — the same image is intended to run on the non-Adv model. The pinned `M5Cardputer` 1.1.1 already picks the keyboard driver from `M5.getBoard()`, so no model-specific code was needed; the detected board is logged at boot for bug reports.
- **Not verified** — the classic Cardputer has not been run: no unit was available. The About screen, `README`, `STATUS.md` and these notes all say so.

Image: 1,098,608 bytes, SHA-256 `46d9aa5a…6a8b`.

### Fixed during this release

- **The About screen was not in the participant build.** `case MODE_ABOUT:drawAbout();break;` had landed inside the `#if POCKETCHAT_ADMIN` block, so the screen was unreachable for participants and the function was stripped as dead code. CI stayed green because nothing verified that a screen was actually dispatched. `scripts/check-participant-build.sh` now requires the exact dispatch call for each participant screen, and the release workflow refuses a firmware that does not embed the version string from `src/main.cpp`.
- **Two About labels overflowed the 240 px canvas** — the German PlatformIO line (234 px) and the "keyboard layout may differ" line, which was clipped in *every* language (up to 336 px in Polish). All five translations are now verified against 228 px.
- **About labels ignored their translations.** Rewording them left the `tr()` call sites holding the old English keys, so German, Spanish and French rendered English. `check-participant-build.sh` now validates that every `tr(...)` key exists in `i18n.h`.
- **The release workflow always built `main`**, even when dispatched from a branch, and could then open a pull request carrying an image main could not reproduce. It now checks out the dispatched ref and publishes only from `main`.

### Build and release plumbing

- The build step publishes compiler errors as `::error` annotations; job logs are not downloadable in every environment, and this made a failing build diagnosable instead of guessed at.
- `build.yml` runs the build check on **every** pull request. Its path filter used to skip the required check on documentation-only changes, which left the branch ruleset blocking the merge with nothing to satisfy it.
- `refresh-release.yml` pushes `release/refresh` and opens a pull request instead of pushing to `main`. The ruleset on `main` has no bypass actors, so a bot push could never satisfy a required check that only appears after that push — every refresh since the ruleset was added had been failing at the commit step while the build passed.

## 2.4.0 — participant release

- Verified on physical Cardputer-Adv: landscape display, interface navigation, chat, and text entry including the `w`/`s`/`j`/`k` fix.
- Includes the display-orientation fix (no redundant rotation), the text-input fix (letters no longer consumed as scrolling; history scrolls on **Fn** + `;` / `.`), and removal of the private-room key-wrap path from the participant build.
- Image: 1,096,528 bytes, SHA-256 `b5aee8ae…b226`.

### Fixes included, in order they landed

#### Typing: w/s/j/k are letters again

- In chat, `w`, `s`, `j`, `k` were matched by the list-navigation helpers before the text-insert branch, so those four letters were consumed as history scrolling and never typed. They now always reach the input line.
- History scrolling moved to **Fn + `;`** (up) and **Fn + `.`** (down), the arrow-printed keys. Those characters are left unconverted by the accent layer so the binding holds in every layout.
- Image rebuilt: 1,096,528 bytes, SHA-256 `b5aee8ae…b226`.
- M5Cardputer 1.1.1, the pinned version, defines no arrow key codes at all (`KeysState` has no `up`/`down`), which is why the scroll binding uses those two characters instead of real arrow members.

#### Fix portrait display

- Removed a redundant `M5Cardputer.Display.setRotation(1)`. `M5Cardputer.begin()` already applies the landscape rotation, so the second call rotated the UI to portrait and clipped the 240×135 sprite.
- Image rebuilt by the release-refresh workflow: 1,096,496 bytes, SHA-256 `d0635ab2…3132`.

#### Participant build contains no key-escrow path

- `release/PocketChat-Cardputer-ADV.bin` rebuilt from the fixed sources: 1,096,512 bytes, SHA-256 `7774257e…7fc3` (superseded by the portrait fix below). The previous image (1,097,648 bytes, `254f6d2c…b205`) still contained the key-wrap path and is superseded.
- Added `.github/workflows/refresh-release.yml`: a manual workflow that rebuilds the image, validates it, and commits it to `release/` so the artifact never drifts from the sources.

- Moved `ecdhToAdmin()` and `sendAdminKeyEnvelope()` behind `#if POCKETCHAT_ADMIN` and gave the latter an inert participant stub, so a participant device can no longer wrap a private-room key for a moderator. Key verification of signed notices is unchanged.
- Added a CI guard that fails if key-wrapping symbols reappear in the participant preprocessor output.
- Documented the exact participant-build scope in `STATUS.md` and `SECURITY.md`.

#### Repository complete

- Participant firmware sources added: `src/main.cpp`, `src/i18n.h`, `src/moderator_public_key.h`.
- App-only binary added at `release/PocketChat-Cardputer-ADV.bin` — 1,097,648 bytes, SHA-256 `254f6d2c76c8b44f93ca59f28ceed4dc3449af49e3cff18e8db65b40edc4b205`.
- CI now builds the committed sources and gates the output on ESP32-S3 chip target, image checksum, and validation hash.
- Fixed CI image validation: `esptool` is installed as an importable module, and `image_info` (deprecated) replaced with `image-info`.
- Removed the placeholder `release/README.md` now that the real artifact is present.
- Documented the participant build's moderator-packet verification and room-key wrap in `STATUS.md`.

#### Repository scaffolding

- Added CI (`.github/workflows/build.yml`): builds `cardputer-adv`, rejects merged/full-flash images, validates the output as an ESP32-S3 application image with a valid checksum, and uploads the app-only binary.
- Added `scripts/sync-release.sh` and `scripts/verify-release.sh` for refreshing `release/` from a build and gating merged images out of a release.
- Added issue templates, a pull request template, and `.gitignore` covering build output and secrets.
- Added `docs/INSTRUKCJA-PL.md` usage guide and `STATUS.md` tracking what is done and outstanding.
- Rewrote `GITHUB_SETUP.md` around the current remote, security settings, and CI verification.
- Documentation only — the participant firmware and its app-only binary are not part of this change.

## Earlier: 2.4.0 GitHub participant release

- Repository and PlatformIO target scoped to the PocketChat participant application.
- Default English UI with settings for English, Polish, German, Spanish, and French.
- Selectable US QWERTY, PL Programmer, DE QWERTZ, ES QWERTY, and FR AZERTY input maps, including an Fn accent layer and custom Latin glyph rendering.
- Improved Wi-Fi scan selection shortcuts.
- Recursive microSD browsing for Wi-Fi file transfers; single-file transfers up to 4 GiB−1, receiver PIN, and SHA-256 verification.
- Screen backlight idle timeout after 60 seconds.
- Expanded English/Polish documentation, GitHub setup, and M5Burner/M5Launcher publication checklist.
- Participant app-only binary rebuilt successfully; physical Cardputer-Adv validation remains outstanding.
