# Beta programme

How PocketChat reaches a stable release, and what a tester is expected to do.

**Current beta:** `2.6.0-beta.3` — the same firmware as beta.2, repackaged so M5Burner can boot it, on top of the LoRa transport from beta.1.

## Why there is a beta at all

`2.6.0` adds the LoRa transport for the M5Stack Cap LoRa-1262. It is the first feature in this repository that has **never carried a frame between two devices**: only one cap was available during development, so nobody has seen the radio initialise on real hardware, the antenna switch energise, or a message cross the air.

Shipping that as a stable release would mean asking people to trust a claim the author cannot make. So it ships as a pre-release, and people with a second unit do the job one unit could not.

## What the beta is

| | |
| --- | --- |
| Version | `2.6.0-beta.3` — shown as `v2.6.0-beta.3 / BETA` on the About screen |
| Release type | GitHub **pre-release**. It does not show as "Latest". |
| Binary | The same app-only `.bin`, 1,126,512 bytes, SHA-256 `b78b03d5…4445`. No separate beta hardware, no different file name. |
| Content | Everything in 2.5.0, plus LoRa, plus the beta.2 text and interface work. The 2.5.0 features are also unflashed, so the beta covers all of it. |

## What beta.3 changed

**A correction, then one hardening.** M5Stack reported that the 2.5.0 image did not run on a **classic Cardputer**; it worked on the Adv. beta.2 blamed that on packaging and presented the merged image as the fix — a guess stated as fact, now withdrawn. The merged image stays because it is right on its own merits (an app-only image cannot boot from `0x0`), not because it answers that report.

The plausible cause in the code is the keyboard driver: `M5Cardputer` 1.1.1 picks the IO-matrix reader for a classic Cardputer and the TCA8418 reader for an Adv, from `M5.getBoard()`, which is set by probing pins. A mis-detected board attaches a driver for a chip that is not there — the screen draws and no key registers. PocketChat now starts the keyboard itself, falls back to the IO matrix when the TCA8418 does not answer at `0x34`, and reports the choice on the serial port.

Nobody has run beta.3 on a classic Cardputer. The lines `[PocketChat] board=… adv=…` and `[PocketChat] keyboard=…` are what settle whether it was the driver, a boot failure, or the flash offset — see `RELEASE-NOTES-2.6.0-beta.3-EN.md`.

## What beta.2 changed

- Accented letters render and can be typed: 53 composed glyphs in `src/glyphs.h`, the keyboard layout follows the selected language, and an install that never chose a keyboard is corrected once.
- Every screen was redrawn on one shared layer (`src/ui.h`): one grid, one header, one dialog card, values aligned right, long text ellipsised at a measured width.
- Both are covered by host-side tests that run in CI (`tools/test_glyphs.sh`, `tools/gen_glyphs.py --check`) and by a renderer that draws the firmware's own screens to PNGs without hardware (`tools/render_firmware.sh`). What the tests cannot prove is how the panel and M5GFX behave on the device — that is still a hardware question, and still part of what the beta is for.

## What has and has not been verified

Verified, by building and by reading the binary:

- The driver compiles against the pinned RadioLib 6.6.0.
- The transport is reachable in the participant build; `scripts/check-participant-build.sh` fails if the send or receive call stops being dispatched.
- The built image contains the band, queue and absent-cap strings, and the version string.
- The text layer passes its own tests: every accented glyph exists, fits its cell, and is painted in the colour it was given.
- Every screen renders from the real firmware sources; the PNGs were inspected, in English and in Polish, in the dark and the light theme.

Not verified — this is what the beta is for:

- that the SX1262 initialises on a real cap;
- that the antenna switch (P0 of the PI4IOE5V6408 at 0x43) energises;
- that two devices exchange a frame, and that the room filter behaves as on the other transports;
- that the duty-cycle accounting matches real airtime;
- that the shared SPI bus survives SD and LoRa in the same session;
- the whole of 2.5.0: the About screen and the seven themes have not been flashed either;
- the beta.2 screens and glyphs on the panel itself, including whether the accent marks read cleanly at 1× zoom on the real font.

## How to report

Reports go to **[Discussions](https://github.com/Jacobikson/PocketChat/discussions)**, in the pinned thread for the current beta. A bug report via Issues also works if the problem is clearly a defect — the template asks for the transport and the serial log.

The text of that pinned thread is kept in [`BETA-REPORTS-POST.md`](BETA-REPORTS-POST.md) so it can be re-posted for a new beta without rewriting it from memory.

What makes a report actionable, in order of value:

1. **The serial log.** Connect over USB, open the monitor at 115200 baud and copy every line starting with `[PocketChat]` or `[LoRa]`. The board line and the radio init code answer most questions on their own.
   ```
   pio device monitor -b 115200
   ```
2. **Whether the radio came up at all.** Settings → `7` in LoRa mode shows `BAND EU868 OK` or `BAND EU868 NO CAP`.
3. **What the queue said.** The chat screen shows `Queued 2/6 ~34s`. A screenshot of that line says whether the duty-cycle accounting is behaving.
4. **Two devices**, if you have them. One cap cannot test a link. Two Cardputers with caps, both on the same band, both in the same room.

Redact Wi-Fi passwords, invite codes, other people's nicknames and personal file names.

## What would make it worth testing, in order

1. Does `[LoRa] ... ready` appear, or does it say `init failed, code N`? That single line is the difference between a working driver and a broken one.
2. Do two devices see each other's messages?
3. Does the queue counter move in the direction you expect — up when you type fast, down as frames go out?
4. Does anything regress on ESP-NOW or Wi-Fi LAN, the two transports that were already working?

## When the beta becomes stable

When the maintainer confirms `2.6.0` on hardware: the radio initialises, and a message crosses between two devices.

Only then:

1. `POCKETCHAT_VERSION` becomes `2.6.0` and `POCKETCHAT_BETA` becomes `0` in `src/main.cpp`;
2. the About screen loses its `BETA` marker;
3. a new image is built and committed through `refresh-release.yml`;
4. `v2.6.0` is published as a normal release, and `v2.6.0-beta.1` stays available and marked as a pre-release.

No date is promised. A stable release that repeats the beta's untested claims would be worse than no stable release.

## Beta history

| Version | Focus | Outcome |
| --- | --- | --- |
| `2.6.0-beta.1` | LoRa transport, plus the unflashed 2.5.0 features | Open — published as a pre-release, 1,125,440 bytes |
