# PocketChat 2.6.0-beta.3

**Fix for the M5Stack catalogue review.** The 2.5.0 submission was rejected with *"the firmware you uploaded failed to boot the device."* The reviewer was right: the release shipped an image that M5Burner cannot boot, because M5Burner and M5Launcher want different files. That is fixed here, and the packaging is now checked by CI.

## What was wrong

The release contained one file, `PocketChat-Cardputer-ADV.bin` — an **application** image. It is built to be written at `0x10000`, on top of a bootloader and partition table that are already on the device. That is how M5Launcher installs firmware, and how it was tested.

M5Burner does something else: it writes **a single file at `0x0`** (its burner is literally `addr = '0x000'`). Give it an application and the bootloader, partition table and OTA selector are never written. The ROM looks at `0x0`, finds nothing it can run, and the screen stays black.

The firmware itself was fine. The file we asked M5Burner to flash was the wrong kind of file.

## What this release contains

| Installer | File | Written at |
| --- | --- | --- |
| **M5Burner** / M5Stack catalogue | `PocketChat-Cardputer-ADV-merged.bin` | `0x0` |
| **M5Launcher** / `esptool` | `PocketChat-Cardputer-ADV.bin` | `0x10000` |

The merged image holds the bootloader at `0x0`, the partition table at `0x8000`, the OTA selector at `0xe000` and the application at `0x10000`, with the gaps filled with `0xFF` so a device comes up as if it were factory-fresh. Both files are attached to this release, and both are listed in `SHA256SUMS.txt`.

Nothing in the application changed apart from the version string, so everything beta.2 added — accented letters that render and type, and the redrawn interface — is in here unchanged.

## So that it cannot happen again

- `scripts/merge-flash-image.sh` builds the merged image and **refuses** to emit one that does not start with a real ESP32-S3 bootloader, has no partition table at `0x8000`, or whose bytes at `0x10000` differ from the application that went in.
- `build.yml` runs that script on every pull request, so a broken merge fails the PR rather than a catalogue review three weeks later.
- `attach-release-assets.yml` re-checks the merged image before uploading and refuses a release that does not carry both files.
- `docs/PUBLISHING.md` had the rule backwards — it said both installers take an application image and forbade merged ones. It now states which installer wants which file, with offsets, and the release checklist requires flashing the merged image from a blank device before any catalogue submission.

I could not run any of this on hardware, so the merged image is verified structurally: a correct ESP32-S3 bootloader at `0x0`, a valid partition table, the exact application bytes at `0x10000`, a valid checksum, and the version string present. **That is not the same as booting it on a device**, and it is the first thing to try.

## If a device is already stuck

A Cardputer flashed with an app-only image at `0x0` has no bootloader. Flash the merged image at `0x0` (or any working firmware by the same route) and it comes back. NVS settings are reset; the microSD card is untouched.

## Still unverified

Everything beta.1 and beta.2 could not verify, unchanged: LoRa has never carried a frame between two devices, the seven themes and the About screen have never been flashed, and the classic Cardputer has never been run. `STATUS.md` keeps the list.

## Image

| Field | Value |
| --- | --- |
| Version | 2.6.0-beta.3 — `v2.6.0-beta.3 / BETA` on the About screen |
| `PocketChat-Cardputer-ADV.bin` (M5Launcher, `0x10000`) | 1,129,808 bytes, SHA-256 `198f40b527adf86646c79b311d005e660ce7430a4c66613c03f4561e0e03332d` |
| `PocketChat-Cardputer-ADV-merged.bin` (M5Burner, `0x0`) | 1,195,344 bytes, SHA-256 `e30a5fbaf06be40e338e5a0c78805f00a5fba0f7e55c2dedf3d7db6b00212431` |

Both built by the **Refresh release artifacts** workflow from the same commit. The merged file was checked independently after the build: `0xE9` header at the start, partition table `AA50` at `0x8000`, OTA selector at `0xE000`, the gap `0x9000–0xE000` all `0xFF`, and the bytes at `0x10000` byte-identical to the app-only image.

## Licence

MIT, © 2026 Jacobikson.
