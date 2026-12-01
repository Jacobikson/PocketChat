# Changelog

## 2.6.0-beta.4 — classic Cardputer: the keyboard driver is no longer taken on trust

**Corrects beta.2's attribution.** M5Stack reported that the 2.5.0 image would not run on a **classic Cardputer** — it worked on the Adv only. beta.2 read that as a packaging problem, said so as fact, and published a merged image as the fix. That was a guess and it was wrong; it is withdrawn below.

What the code actually says, and what can be done about it without the hardware:

- `M5Cardputer` 1.1.1 picks its keyboard reader from `M5.getBoard()`: an IO matrix for the classic Cardputer, a TCA8418 for the Adv. `M5.getBoard()` is set by probing pins during `M5.begin()`. If that probe concludes "ADV" on a classic unit, the TCA8418 driver is attached to a chip that is not on the board: **the screen renders normally and no key ever registers.** That matches "it only worked on the Adv", and it is the failure this release removes.
- PocketChat now starts the keyboard itself (`M5Cardputer.begin(cfg, false)` + `beginKeyboard()`). If the board table says ADV but the TCA8418 at `0x34` does not answer on the internal I²C bus, the IO-matrix reader is installed instead of a driver for absent hardware.
- The boot log says which driver runs: `[PocketChat] keyboard=tca8418 | io-matrix | io-matrix (forced)`.
- `tools/test_keyboard_choice.cpp` pins that rule and runs in CI with the text-layer tests.

**Not verified, and stated as unknown rather than as a fix:** nobody has run this on a classic Cardputer. Three causes fit the report equally well, and only the device separates them — a board mis-detection choosing the wrong keyboard driver (addressed above), an outright boot failure before the UI is drawn, or an image flashed at the wrong offset. The line that settles it is the serial log at 115200 baud: `[PocketChat] board=… adv=0/1`, then `[PocketChat] keyboard=…`. Without that line, any further change is guessing.

### Why beta.4 exists

`2.6.0-beta.3` was published with these notes while its images had been built before this code existed — `[PocketChat] keyboard=` was not in the beta.3 binary. beta.4 is the same release with the fix actually inside the image. The publish workflows now refuse an image that lacks the `[PocketChat] keyboard=` boot line — a version string alone survives a stale build, that line does not.

### Kept from beta.2's work

The merged image (`PocketChat-Cardputer-ADV-merged.bin`, flashed at `0x0`) is still published beside the app-only one, and its checks still run — but it is described for what it is: **a packaging improvement, offered on its own merits, not the fix for this report.** An app-only image cannot boot from `0x0` on any Cardputer.

## 2.6.0-beta.2 — Polish letters and a redesigned interface

- **Polish (and German, Spanish, French) letters now render.** The panel font has no glyphs above U+007E, so every accented character used to arrive as a box or a `?`. `src/glyphs.h` now carries 53 composed glyphs — `ĄąĆćĘęŁłŃńÓóŚśŹźŻż`, `ÄäÖöÜüß`, `ÁáÉéÍíÚúÑñÀàÈèÙùÂâÊêÎîÔôÛûÇç` — drawn by `drawAccentedGlyph()`: the base letter from the panel font plus its mark, positioned for the five-column cell. The mark is drawn in the colour of the surrounding text, which is what makes them legible on the light theme instead of a colour of their own.
- **Typing them works too.** The keyboard layout follows the selected language (`defaultKeyboardForLanguage`), and an install from before that behaviour — where `kbd` was stored but never chosen — is corrected once, marked with `kbdset`. Without this a Polish user stayed on a US layout with no way to reach ą/ć/ę.
- **Every screen redesigned** on one shared drawing layer, `src/ui.h`: a 240×135 grid with a 22 px header, a hairline, 12 px rows, aligned right-hand values, a footer hint line, and one dialog card (12, 14, 216×107) used by every dialog. Rewritten on it: chat, settings, network, about, files, file target and PIN, nickname, invite-code create and join, Wi-Fi setup and scan, and both pickers. Result: labels line up, long strings are ellipsised at a measured width instead of running off the panel, and the accent colour means "this is yours" everywhere.
- **Seven settings rows fit** because the keys that carry no value (`8` language, `9` keyboard, `0` about) moved into the hint line — they stayed live, the footer just says where they are.
- **About** now shows the version through a sized buffer, and the whole redesigned interface respects each of the seven themes via `palette()`.

The release is published as **`v2.6.0-beta.2`** (pre-release; `v2.5.0` keeps the Latest badge), image 1,126,512 bytes, SHA-256 `b78b03d5ec6a06bb8f844f4bfb9e4354724df2260c3ea1782cc35a5810d44445`. Release notes: `docs/RELEASE-NOTES-2.6.0-beta.2-EN.md` and `-beta.2.md`.

### Verifying the text layer

Two host-side tools ship with the source, because these bugs only appear on a screen:

- `tools/test_glyphs.cpp` (run by `tools/test_glyphs.sh`) asserts that all 53 glyphs exist, stay inside their five columns, are painted in the colour they were given, and advance exactly 6 px.
- `tools/render_firmware.sh` compiles the real `main.cpp` and `lora.cpp` against `tools/stubs/`, calls the firmware's own `draw…()` functions, and writes one PNG per screen — including Polish variants — so a layout can be looked at without hardware.

Both run in CI, together with `tools/gen_glyphs.py --check`, which fails if `src/glyphs.h` no longer matches the generator.

### Not verified

The redesigned interface and the accented glyphs have **not** been run on hardware. They are verified by the tests above, by a host compile of the real sources, and by looking at the rendered screens; the panel's own font and M5GFX's text colour handling are the only differences left between a render and the device.

## 2.6.0-beta.1 — LoRa transport (beta)

- **LoRa chat** with the M5Stack Cap LoRa-1262 (SX1262, SKU U214), as a third transport next to ESP-NOW and Wi-Fi LAN. Chosen in Settings → Network → `4`, persisted, and applied at boot. The old `wifi` flag is kept in step so a downgrade still boots into the last mode.
- **Duty-cycle accounting.** Every frame's airtime is computed from the spreading factor, bandwidth and coding rate, then reserved against a sliding-hour budget: 1% on EU868. A message that does not fit waits in a bounded FIFO instead of going out, and the chat screen shows the queue depth and the expected wait. Presence drops from 10 s to 10 min on LoRa, because a 10 s heartbeat would consume the entire budget by itself.
- **Selectable band**, EU868 (default, 868.1 MHz, 14 dBm) or US915. Stored in flash; the active band is on screen. The default is the legal choice for Poland.
- **Shared SPI bus.** The cap uses SCK/MOSI/MISO 40/14/39 — the microSD pins — with its own chip select on G5. One `SPIClass` serves both; the SD card keeps G12.
- **Antenna switch** on P0 of the PI4IOE5V6408 expander at 0x43 is raised before the SX1262 is initialised. Without it the cap receives nothing.
- **File transfer is refused in LoRa mode** and the screen says why, rather than starting a transfer that cannot finish.

Image: 1,125,440 bytes, SHA-256 `5e03ba34313d8d039dd6736eba902efeb84067c2ca7b7a3f5e04a3a455c10cd3`. Reports `v2.6.0-beta.1` on the About screen.

### Beta

This is a pre-release. The About screen shows `v2.6.0-beta.1` with a `BETA` marker. It becomes stable `2.6.0` when the maintainer confirms on hardware that the radio initialises and a message crosses between two devices — see `docs/BETA.md`, which also says where to report and what a useful report contains.

### Not verified

LoRa has **not** been tested on hardware: one cap was available and no second LoRa device. The driver compiles against the pinned RadioLib 6.6.0, the transport is reachable in the participant build (a guard fails if it stops being dispatched), and the built image contains the band, queue and absent-cap strings. Whether the radio comes up on a real cap, whether the antenna switch is energised, and whether two devices can exchange a frame are all open. `STATUS.md` lists the specifics.

### Fixed while building this

- RadioLib is pinned to **6.6.0**, the version the M5Stack cap documentation targets. 7.x changed `startTransmit` to take a const buffer, and 6.x has no `getPacketSent()`; TX completion is the `TX_DONE` IRQ, read and then cleared by `finishTransmit()`.
- `tcxoVoltage` is passed as 0: the cap has no TCXO, and asking the SX1262 to wait for one makes `begin()` time out.
- `check-participant-build.sh` now collects angle-bracket includes from every source file, not just the entry point, so a new header does not break the guard.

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
