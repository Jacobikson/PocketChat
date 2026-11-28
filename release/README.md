# Release artifacts

This directory holds the artifacts that match the latest published tag.

| File | Status |
| --- | --- |
| `PocketChat-Cardputer-ADV.bin` | **Not yet added.** The app-only image from the participant build belongs here. |
| `SHA256SUMS.txt` | Regenerated together with the image by `scripts/sync-release.sh`. |

## Why the binary is not committed yet

The documented participant build is 1,097,648 bytes with SHA-256:

```
254f6d2c76c8b44f93ca59f28ceed4dc3449af49e3cff18e8db65b40edc4b205
```

That figure comes from an earlier build and has not been reproduced in this repository, because the firmware sources are not committed here yet. The binary will be added from a verified build rather than reconstructed, so the tree never carries an artifact nobody can rebuild or check.

## Adding the artifact

```sh
pio run -e cardputer-adv
scripts/sync-release.sh
git add release/PocketChat-Cardputer-ADV.bin release/SHA256SUMS.txt
```

`scripts/verify-release.sh` must pass before the file is committed. It rejects merged/full-flash images, which must never be published as M5Launcher/M5Burner apps.

See [../docs/PUBLISHING.md](../docs/PUBLISHING.md) for the full release process.
