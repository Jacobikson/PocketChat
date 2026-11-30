<!-- Paste this into Discussions → New discussion → General, then pin it. It is the pinned thread that docs/BETA.md and the release notes point at. Keep it in step with the current beta. -->

This is the thread for **`2.6.0-beta.1`** — the first build with LoRa, for the M5Stack Cap LoRa-1262.

**Download:** [v2.6.0-beta.1](https://github.com/Jacobikson/PocketChat/releases/tag/v2.6.0-beta.1) — app-only image, `PocketChat-Cardputer-ADV.bin`, 1,125,440 bytes, SHA-256 `5e03ba34313d8d039dd6736eba902efeb84067c2ca7b7a3f5e04a3a455c10cd3`. It shows `v2.6.0-beta.1 / BETA` on the About screen; if yours does not, you are running a different file.

**Why it is a beta:** LoRa has never carried a frame between two devices. One cap was available during development and there was no second LoRa unit, so nobody has seen the radio initialise on real hardware, the antenna switch energise, or a message cross the air. Everything else in the build is code that has at least been built and checked statically — the 2.5.0 features were never flashed either.

**What makes a report useful, in order:**

1. **The serial log.** USB, 115200 baud, copy every line starting with `[PocketChat]` or `[LoRa]`:
   ```
   pio device monitor -b 115200
   ```
   `[LoRa] ... ready` versus `init failed, code N` is the single most valuable line in the project right now.
2. **Whether the cap was seen at all.** Settings → `7` in LoRa mode shows `BAND EU868 OK` or `BAND EU868 NO CAP`.
3. **The queue line.** The chat screen shows `Queued 2/6 ~34s`; a screenshot of it says whether duty-cycle accounting behaves.
4. **Two devices, if you have them.** One cap cannot test a link. Two Cardputers with caps, same band, same room.

Please redact Wi-Fi passwords, invite codes, other people's nicknames and personal file names.

**Questions worth answering, in order of value:**

- Does the radio come up?
- Do two devices see each other's messages?
- Does the queue counter move the way you expect?
- Does anything regress on ESP-NOW or Wi-Fi LAN, the two transports that already worked?

**Filing an Issue instead:** the bug template has `LoRa (Cap LoRa-1262)`, a serial-log field and the beta version placeholder. Use it if the problem is clearly a defect rather than a question.

**When this stops being a beta:** when the maintainer confirms on hardware that the radio initialises and a message crosses between two devices. Then `2.6.0` ships without the suffix and without the `BETA` marker. There is no date. Whole programme: [docs/BETA.md](https://github.com/Jacobikson/PocketChat/blob/main/docs/BETA.md).
