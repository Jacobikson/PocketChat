# Repository status

What this repository currently contains, and what is still outstanding. Kept honest on purpose: nothing here is marked done until it exists in the tree.

_Last updated: 2026-11-28_

## Done

| Item | State |
| --- | --- |
| Licence | MIT (`LICENSE`) |
| Participant documentation | `README.md`, `README_PL.md`, `docs/INSTRUKCJA-PL.md` |
| Publishing guide | `docs/PUBLISHING.md` — app-only rule, M5Launcher, M5Burner, checksums |
| Community/security docs | `SECURITY.md`, `CONTRIBUTING.md`, `CHANGELOG.md`, `GITHUB_SETUP.md` |
| Build configuration | `platformio.ini`, target `cardputer-adv`, 8 MB flash, app-only output |
| CI | `.github/workflows/build.yml` — builds, rejects merged images, validates ESP32-S3, uploads artifact |
| Issue/PR templates | `.github/ISSUE_TEMPLATE/`, `.github/pull_request_template.md` |
| Release tooling | `scripts/sync-release.sh`, `scripts/verify-release.sh` |

## Outstanding

1. **Firmware sources** — `src/` is not committed, so CI cannot build and a clone cannot reproduce the app.
2. **App-only binary** — `release/PocketChat-Cardputer-ADV.bin` is absent. The documented build was 1,097,648 bytes, SHA-256 `254f6d2c76c8b44f93ca59f28ceed4dc3449af49e3cff18e8db65b40edc4b205`. Not reproduced or re-verified here.
3. **Physical hardware validation** — all five UI languages, keyboard maps and the Fn accent layer, UTF-8 input and backspace, Wi-Fi and ESP-NOW chat, SD file transfer with SHA-256 check, screen sleep/wake.
4. **GitHub-side configuration** — private vulnerability reporting, `main` branch protection requiring the build check, repository description and topics.
5. **Release** — no tag exists. A release needs the verified app-only `.bin`, `SHA256SUMS.txt`, and cover image, after hardware testing.
6. **Store publication** — M5Burner catalogue submission has not been made.

## Not claimed

Physical tests have not been performed as part of this repository's history, and nothing has been published to M5Burner or M5Launcher catalogues.
