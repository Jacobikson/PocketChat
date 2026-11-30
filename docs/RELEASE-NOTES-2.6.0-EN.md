# PocketChat 2.6.0-beta.1

**This is a beta.** It adds LoRa — PocketChat now talks over the optional **M5Stack Cap LoRa-1262**, long range, no router, no access point — and it has never carried a frame between two devices.

Why it is a beta, what exactly is unverified, and what makes a useful report: [docs/BETA.md](https://github.com/Jacobikson/PocketChat/blob/main/docs/BETA.md). Reports go to [Discussions](https://github.com/Jacobikson/PocketChat/discussions), or to Issues with the bug template.

If you want the last build confirmed on hardware, use **2.4.0**.

## What's new

### LoRa as a third transport

Settings → Network → `4`. The device restarts into LoRa mode, and the choice is remembered. `1` and `2` switch back to ESP-NOW and Wi-Fi LAN. The same rooms, the same message framing, the same envelope as the other two modes.

### The band is a legal choice, not a preference

In LoRa mode, key `0` cycles the band and restarts:

| Band | Frequency | Power | Use |
| --- | --- | --- | --- |
| **EU868** (default) | 868.1 MHz | 14 dBm | Europe, including Poland |
| US915 | 902.3 MHz | 20 dBm | United States |

Choosing the wrong one is the operator's responsibility, and the active band is always on screen.

### Why messages wait

EU868 permits transmission for **1% of the time**. One chat frame occupies roughly 130 ms of airtime at SF9, so a handful of messages per minute is the physical and legal ceiling — this is not a real-time chat and no firmware can make it one.

PocketChat computes each frame's airtime and reserves it against a sliding-hour budget. What does not fit is queued, and the chat screen says so:

```
Queued 2/6  ~34s
```

Two messages waiting, the next one leaves in about half a minute. When the queue is full the message is **refused with a message**, never dropped silently. Presence frames are slowed from 10 s to 10 min for the same reason — a 10 s heartbeat would eat the entire hourly budget on its own.

### What LoRa will not do

File transfer is refused in LoRa mode and the screen says `LoRa cannot carry files`. Switch to Wi-Fi LAN to move files. Private rooms with invite codes remain on ESP-NOW and Wi-Fi LAN; LoRa carries the public rooms.

### Hardware notes

- The cap shares SCK/MOSI/MISO (40/14/39) with the microSD slot and takes chip select G5; the SD card keeps G12. One SPI bus, two chip selects.
- The RF antenna switch hangs off P0 of a PI4IOE5V6408 expander at 0x43 and is raised before the radio starts. Without it the cap receives nothing.
- **Fit the antenna before powering on.** Transmitting without one can permanently damage the module.
- The cap also carries a GNSS receiver; PocketChat does not use it.

## Not verified

**LoRa has not been tested on hardware.** One cap was available and there was no second LoRa device, so no frame has ever been received from a peer. This is the reason the release is a beta rather than a stable version.

Verified: the driver compiles against the pinned RadioLib 6.6.0; the transport is reachable in the participant build (a guard fails the build if the send or receive call stops being dispatched); the built image contains the band, queue and absent-cap strings.

Not verified: that the SX1262 initialises on a real cap, that the antenna switch is energised, that two devices exchange a frame, and that the duty-cycle accounting matches real airtime. `STATUS.md` lists each of these.

## Image

| Field | Value |
| --- | --- |
| File | `PocketChat-Cardputer-ADV.bin` (app-only) |
| Version | 2.6.0-beta.1 — shown as `v2.6.0-beta.1 / BETA` on the About screen |
| Size | 1,125,440 bytes |
| SHA-256 | `5e03ba34313d8d039dd6736eba902efeb84067c2ca7b7a3f5e04a3a455c10cd3` |

Built and validated by CI (participant boundary check, app-only ESP32-S3 image check, checksum and validation hash in `esptool image-info`). The bytes were checked directly for the LoRa strings (`EU868`, `US915`, `LoRa cap not detected`, the queue format), for `2.6.0-beta.1` and for the `BETA` marker.

**Not flashed, and LoRa has never carried a frame between two devices.**

## Unchanged, and no better verified than before

The code of the other transports is untouched by this release, but "untouched" is not "tested". Text entry, landscape orientation and general navigation were confirmed on hardware **in 2.4.0**, and nothing since has been flashed. The seven themes, the About screen, the classic Cardputer, two-device ESP-NOW and Wi-Fi LAN chat, private rooms, file transfer and the full language/keyboard matrix remain unverified. `STATUS.md` keeps the list.

## Licence

MIT, © 2026 Jacobikson.
