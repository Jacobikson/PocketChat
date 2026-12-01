<!-- Paste this into Discussions → New discussion → General, then pin it. It is the pinned thread that docs/BETA.md and the release notes point at. Keep it in step with the current beta. -->

This is the thread for **`2.6.0-beta.2`** — accented letters that actually render, a redrawn interface, and the LoRa transport from beta.1.

**Download:** [v2.6.0-beta.3](https://github.com/Jacobikson/PocketChat/releases/tag/v2.6.0-beta.3). Two files, and which one you want depends on how you install:

- **M5Burner / M5Stack catalogue:** `PocketChat-Cardputer-ADV-merged.bin`, flashed at `0x0`.
- **M5Launcher / esptool:** `PocketChat-Cardputer-ADV.bin`, at `0x10000`.

Whichever you use, the About screen must say `v2.6.0-beta.3 / BETA`; if it does not, you are running a different file. Sizes and hashes are in `SHA256SUMS.txt` on the release.

**What beta.2 asks of you first:** Polish, German, Spanish and French letters — type them with **Fn** + the letter and look at them. Do the accents sit on the letter, is the mark the same colour as the text, does anything overlap the next character? And does the new layout hold up: values aligned right, nothing running off the screen, the footer telling you the right keys? Those are checked by host tests and by rendering the firmware's own draw functions, but the panel is the judge.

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

- Do accented letters type and read correctly, on your language and layout?
- Does any label overflow, collide or disappear on the new screens?
- Does the radio come up?
- Do two devices see each other's messages?
- Does the queue counter move the way you expect?
- Does anything regress on ESP-NOW or Wi-Fi LAN, the two transports that already worked?

**Filing an Issue instead:** the bug template has `LoRa (Cap LoRa-1262)`, a serial-log field and the beta version placeholder. A photo of the screen is worth more than a description for anything in this list. Use it if the problem is clearly a defect rather than a question.

**When this stops being a beta:** when the maintainer confirms on hardware that the radio initialises and a message crosses between two devices. Then `2.6.0` ships without the suffix and without the `BETA` marker. There is no date. Whole programme: [docs/BETA.md](https://github.com/Jacobikson/PocketChat/blob/main/docs/BETA.md).
