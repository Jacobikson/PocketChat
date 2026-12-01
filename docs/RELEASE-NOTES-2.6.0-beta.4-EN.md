# PocketChat 2.6.0-beta.4

**M5Stack reported that the 2.5.0 image did not run on a classic Cardputer.** It ran on the Cardputer-Adv. This release hardens the one place in the code where that can plausibly come from — and says plainly what is still unknown.

## Why beta.4 and not beta.3

`2.6.0-beta.3` was published with notes describing the keyboard fallback below, but its images were built **before** that code existed — the check reported here lives in `[PocketChat] keyboard=` and beta.3's binary does not contain that string. beta.4 is the same release with the fix actually inside it. If you installed beta.3, move to beta.4. The publish workflows now reject an image without that boot line, so this cannot repeat quietly.

## Correction to the previous notes

An earlier version of these notes blamed that report on a packaging problem and presented the merged image as the fix. That was a guess stated as a fact. It is withdrawn: the merged image is a real improvement, but it is not evidence about this report.

## What is plausible, from the code

`M5Cardputer` 1.1.1 chooses its keyboard driver from `M5.getBoard()` — an IO matrix for the classic Cardputer, a TCA8418 for the Adv. The board is identified by probing pins inside `M5.begin()`. If that probe concludes "ADV" on a classic unit, the library attaches the TCA8418 driver to a chip that is not on the board, and the result is exactly what "only works on the Adv" looks like: **the screen is fine and no key ever registers.**

PocketChat no longer accepts that conclusion on trust:

- it starts the keyboard itself, after `M5Cardputer.begin(cfg, false)`
- if the board table says ADV but the TCA8418 does not answer at `0x34` on the internal I²C bus, it installs the IO-matrix reader instead of a driver for absent hardware
- the boot log says which driver is running:

```
[PocketChat] board=1 adv=0
[PocketChat] keyboard=io-matrix
```

`tca8418`, `io-matrix`, or `io-matrix (forced)` when the board table and the probe disagreed.

## What is still unknown

Nobody has run this release on a classic Cardputer, and I will not claim otherwise. Three explanations fit the report, and only the device distinguishes them:

| Cause | What you would see | Settled by |
| --- | --- | --- |
| Wrong keyboard driver from a mis-detected board | interface drawn, keys dead | the `keyboard=` boot line; this release fixes it |
| Boot failure before the UI | black screen, or a reset loop | the serial log |
| Image flashed at the wrong offset | black screen | how it was flashed |

The serial log at 115200 baud is the only thing that settles it:

```
pio device monitor -b 115200
```

If the device prints nothing at all, the firmware never reached `setup()` — then it is not the keyboard, and the first thing to try is a full erase and the merged image at `0x0`.

## Which file to flash

| Installer | File | Offset |
| --- | --- | --- |
| M5Burner / M5Stack catalogue | `PocketChat-Cardputer-ADV-merged.bin` | `0x0` |
| M5Launcher / esptool | `PocketChat-Cardputer-ADV.bin` | `0x10000` |

This is a packaging correction offered on its own merits: an app-only image cannot boot when it is written at `0x0`, on any Cardputer.

## Verification

- `tools/test_keyboard_choice.cpp` pins the driver rule — classic → IO matrix; ADV without a TCA8418 → IO matrix; ADV with one → TCA8418 — and runs in CI with the text-layer tests.
- The firmware compiles clean against the host stubs; the participant boundary check passes.
- **Nothing here has been flashed.** No classic Cardputer was available.

## Licence

MIT, © 2026 Jacobikson.
