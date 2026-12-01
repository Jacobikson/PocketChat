# Publishing PocketChat for M5Stack (M5Burner and M5Launcher)

This guide covers publishing the **participant application** for M5Stack Cardputer-Adv. It describes the artifacts a release needs and how they are produced. It does not describe any other build.

## After a refresh run

`refresh-release.yml` builds the image and pushes it to the `release/refresh` branch, because `main` is protected and a bot cannot push to it. It then opens a pull request. Two things go wrong quietly, so check both:

- **The pull request is a new one.** A run that "updates" an existing pull request and does not give you a new URL has probably rewritten a *merged* one. That happened once: a refresh reported success, the run was green, and the image never reached `main`.
- **The image is the one you expect.** Read the version string out of the published bytes rather than trusting the job summary:

```bash
git show origin/release/refresh:release/PocketChat-Cardputer-ADV.bin | grep -ao '2\.6\.0[^"]*' | head -1
```

## Attaching the files to a release

Attachments go through `uploads.github.com`, which is not reachable from every environment — from some you get a bare `EOF` with no explanation, and the release keeps zero assets. If that happens, use the workflow:

```bash
gh workflow run attach-release-assets.yml -f tag=v2.6.0-beta.3
```

It checks out the tag, verifies `SHA256SUMS.txt` against the binary, refuses to upload an image that does not contain the tag's own version string, uploads both files, and then fails if fewer than two assets are attached. Publication comes first: a tag has to exist before anything can be attached to it.

## Beta releases

A build that adds a feature nobody has run on hardware goes out as a **pre-release**, not a normal release. `docs/BETA.md` describes the programme in full; the procedure is:

1. Set the version with a suffix in `src/main.cpp` (`POCKETCHAT_VERSION = "2.6.0-beta.3"`) and leave `POCKETCHAT_BETA` at `1`. The About screen then shows the version and a `BETA` marker, so a report can be dated against it.
2. Build and commit the image through `refresh-release.yml` as usual.
3. Create the release with `--prerelease --latest=false`. A pre-release must not become "Latest" on the repository page.
4. Update the beta table in `docs/BETA.md`.

Promoting to stable is a separate commit: drop the suffix, set `POCKETCHAT_BETA` to `0`, rebuild the image, and publish the same version number without the suffix. The tag must be `v2.6.0`, not a rename of `v2.6.0-beta.1`.

## Two images, because the two installers want different things

This section used to say that M5Burner installs an application image. It does
not — it writes one file at `0x0`, and an app-only file cannot boot from there.

That is a real defect in the release files, fixed by publishing both images. It
is **not** the explanation for M5Stack's comment on 2.5.0: that report was about
a classic Cardputer, where the Adv-only behaviour points at the keyboard driver.
Do not reuse this section as the cause of that report; see `CHANGELOG.md`.

| Installer | What it writes | Which file |
| --- | --- | --- |
| **M5Launcher** (on the device) | the application, at `0x10000`, over an existing bootloader and partition table | `PocketChat-Cardputer-ADV.bin` |
| **M5Burner** and the **M5Stack catalogue** | *one* file, at **`0x0`** | `PocketChat-Cardputer-ADV-merged.bin` |

Hand the app-only image to M5Burner and the bootloader and partition table are
never written: the ROM finds nothing to jump to and the screen stays black. That
is a packaging bug, not a firmware bug — the same bytes boot when something else
has already laid down a bootloader.

So a release carries **both**:

- **`PocketChat-Cardputer-ADV.bin`** — app-only, for M5Launcher and for anyone
  flashing at `0x10000` with `esptool`. Its meaning never changes.
- **`PocketChat-Cardputer-ADV-merged.bin`** — bootloader at `0x0`, partition
  table at `0x8000`, OTA selector at `0xe000`, application at `0x10000`, gaps
  filled with `0xFF`. This is the file for M5Burner and the M5Stack catalogue,
  and the one to flash at `0x0`.

`scripts/merge-flash-image.sh` produces the merged image and refuses to emit one
that does not start with a real ESP32-S3 bootloader, has no partition table at
`0x8000`, or whose bytes at `0x10000` differ from the application that went in.
`build.yml` runs it on every pull request, so an unbootable image fails there
rather than in a catalogue review.

### Guarding against an image that does not contain its own fix

`2.6.0-beta.3` was published with release notes describing the keyboard-driver
fallback while its images had been built before that code existed. The version
string was in the binary, so a version check would not have caught it. Both
`refresh-release.yml` and `attach-release-assets.yml` now also require the boot
line `[PocketChat] keyboard=` to be present in the image they are about to
publish, so a build that predates the fix fails the workflow instead of a user.

### Flashing by hand

```bash
# whole device, from a blank or unknown state (what M5Burner does)
esptool.py --chip esp32s3 write_flash 0x0 release/PocketChat-Cardputer-ADV-merged.bin

# app only, keeping bootloader, partitions and saved settings
esptool.py --chip esp32s3 write_flash 0x10000 release/PocketChat-Cardputer-ADV.bin
```

## Release artifacts

A release contains exactly:

| File | Purpose |
| --- | --- |
| `PocketChat-Cardputer-ADV.bin` | App-only image for M5Launcher, and for `esptool` at `0x10000` (source: `.pio/build/cardputer-adv/firmware.bin`) |
| `PocketChat-Cardputer-ADV-merged.bin` | Full image for M5Burner and the M5Stack catalogue, flashed at `0x0` (source: `scripts/merge-flash-image.sh`) |
| `SHA256SUMS.txt` | Checksums of both images |
| Cover / icon image | Store listing artwork |

Repository copy: place both `.bin` files and `SHA256SUMS.txt` in `release/` so the source tree and the release tag always agree.

## Producing a release

1. Build from a clean tree:

   ```sh
   pio run -e cardputer-adv -t clean
   pio run -e cardputer-adv
   ```

2. Copy and checksum the app-only image:

   ```sh
   cp .pio/build/cardputer-adv/firmware.bin release/PocketChat-Cardputer-ADV.bin
   scripts/verify-release.sh
   ( cd release && sha256sum PocketChat-Cardputer-ADV.bin > SHA256SUMS.txt )
   ```

   The script must report `ESP32-S3`, a valid checksum, and a valid validation hash. A file that fails any of these checks is not publishable. It runs `python -m esptool`, so install it first with `pip install esptool`; PlatformIO's bundled copy is not importable as a module.

3. Record the size and SHA-256 in `CHANGELOG.md` under the version heading.

4. Commit the refreshed artifacts, tag, and publish:

   ```sh
   git commit -am "Release PocketChat participant firmware <version>"
   git tag -a v<version> -m "PocketChat participant <version>"
   git push origin main --tags
   gh release create v<version> \
     release/PocketChat-Cardputer-ADV.bin \
     release/SHA256SUMS.txt \
     --title "PocketChat <version>" --notes-file <(sed -n '/^## <version>/,/^## /p' CHANGELOG.md)
   ```

5. Attach the cover image to the release as well.

Record the tested hardware and date in the release notes. The 2.4.0 image has been exercised on a Cardputer-Adv (interface, chat, text entry, display orientation); see `STATUS.md` for the exact scope before extending the notes.

The 2.5.0 image adds the About screen, seven themes and classic-Cardputer support, but **none of that has been run on hardware yet** — the only confirmed hardware tests are the 2.4.0 ones. Do not describe the classic Cardputer as working in any release text: it has never been run. `docs/RELEASE-NOTES-2.5.0.md` is written with that caveat already in place.

## M5Launcher

M5Launcher installs apps from the SD card:

1. Insert a FAT32 microSD card.
2. Copy `PocketChat-Cardputer-ADV.bin` to the apps directory used by M5Launcher on the SD card.
3. In M5Launcher, refresh the app list and start PocketChat.
4. Re-enter the app after installing to confirm it starts from a cold boot.

Users can also install the same app-only image over USB with the launcher's file-transfer/serial option. Both paths need the app-only image.

## M5Burner

M5Burner distributes catalog firmware. Repository-side preparation for a submission:

- the app-only `.bin` from the release,
- a square cover/icon image,
- a short description of the participant app (see `README.md`),
- version string matching the tag and `CHANGELOG.md`,
- release notes listing what changed.

Submit through M5Stack's current official M5Burner catalog process; the catalog requirements and submission route change over time, so follow their published instructions rather than a copy kept here. Keep the listing text limited to the participant application.

## Reproducibility

The app image embeds build time, toolchain identity, and ELF metadata, so rebuilding the same sources on a different machine produces a different SHA-256. Do not treat a hash mismatch against an older build as a defect, and do not gate a release on byte-identical output.

A release is verified by image validity instead: `scripts/verify-release.sh` and CI both check the chip target, checksum, and validation hash. The checksum file exists so users can confirm their download arrived intact, not to prove the build is byte-reproducible.

## Verifying a download

Users should verify before flashing:

```sh
sha256sum -c SHA256SUMS.txt
```

Windows PowerShell:

```powershell
(Get-FileHash PocketChat-Cardputer-ADV.bin -Algorithm SHA256).Hash
```

Compare against `SHA256SUMS.txt`. A mismatch means the download is corrupt or was replaced; do not flash it.

## Checklist

- [ ] Clean build of `cardputer-adv` succeeded
- [ ] `PocketChat-Cardputer-ADV.bin` came from `.pio/build/cardputer-adv/firmware.bin` (app-only)
- [ ] `PocketChat-Cardputer-ADV-merged.bin` was built by `scripts/merge-flash-image.sh` and starts with an ESP32-S3 bootloader — **this is the file M5Burner gets**
- [ ] `scripts/verify-release.sh` reports ESP32-S3 with valid checksum and validation hash
- [ ] **Flashed on a real device from a blank state**, i.e. the merged image at `0x0`, before any catalogue submission
- [ ] `SHA256SUMS.txt` regenerated and committed
- [ ] Size and SHA-256 recorded in `CHANGELOG.md`
- [ ] Physical tests completed and noted
- [ ] Tag, release, cover image, and repository `release/` directory all match
