# PocketChat 2.6.0-beta.2

**This is a beta.** It fixes the letters that were never part of the panel font and redraws the whole interface. The LoRa transport from beta.1 is unchanged and still has never carried a frame between two devices.

Why it is a beta, what exactly is unverified, and what makes a useful report: [docs/BETA.md](https://github.com/Jacobikson/PocketChat/blob/main/docs/BETA.md). Reports go to [Discussions](https://github.com/Jacobikson/PocketChat/discussions), or to Issues with the bug template.

If you want the last build confirmed on hardware, use **2.4.0**.

![Chat in English and Polish, the Daylight theme, Settings, Network and About](https://github.com/Jacobikson/PocketChat/raw/main/docs/img/screens-2.6.0-beta.2.png)

Renderings of the firmware's own draw functions, not photographs of the panel.

## Polish letters, at last

The panel font holds nothing above `U+007E`. Every `ą`, `ł`, `ż`, `ä`, `ñ` used to arrive as a box or a `?` — which is why "Polish characters do not work". Removing them from the interface was not an option, so the app now draws them itself.

- **53 composed glyphs**: `ĄąĆćĘęŁłŃńÓóŚśŹźŻż`, `ÄäÖöÜüß`, `ÁáÉéÍíÚúÑñ`, `ÀàÈèÙù`, `ÂâÊêÎîÔôÛû`, `Çç`.
- Each one is the base letter from the panel font plus its mark — acute, grave, dieresis, dot, ring, circumflex, tilde, ogonek, cedilla — placed in the five-column cell so neighbours never collide.
- The mark is drawn **in the colour of the surrounding text**. Earlier attempts gave an accented letter a colour of its own, which made it vanish on the light theme. That was the "they looked wrong" half of the problem.
- **Typing works too.** The keyboard layout now follows the selected language, so choosing Polish selects `PL Programmer`. An install from before that behaviour — language already Polish, layout still US — is corrected once at boot instead of leaving the user with no way to reach `ą`.

Hold **Fn** and press the letter to type its accented form: `Fn`+`a` → `ą`, `Fn`+`l` → `ł`, `Fn`+`z` → `ż`, and so on for German, Spanish and French.

## The whole interface redrawn

Every screen now goes through one shared layout (`src/ui.h`) instead of 30 ad-hoc coordinates:

- A 22 px header with the title on the left and live status on the right, closed by a hairline.
- Rows on a 12 px pitch, with the value right-aligned in its own colour, so a list of settings reads as a table.
- One dialog card — same margin, same title bar, same footer — for the nickname, invite code, Wi-Fi password, PIN and picker screens.
- Long text is **ellipsised at a measured width** instead of running off the panel; several labels that used to be cut in half now fit.
- A footer line that says what the keys do in the current screen, and states outright when a key is unavailable (`LoRa cannot carry files`).
- The accent colour means one thing everywhere: this is yours, or this is active. Green/amber/red mean ok/warning/failure, and all seven themes get their own versions because a green that reads on Midnight is invisible on Daylight.

Settings keeps seven rows and moves `8` language, `9` keyboard and `0` about into the hint line — they stayed live, the screen just says where they are.

## Testing without hardware

Two host-side tools ship with the source and run in CI, because this class of bug is invisible to a compiler:

- `tools/test_glyphs.sh` — all 53 glyphs exist, stay inside their five columns, are painted in the colour they were given, and advance exactly 6 px.
- `tools/render_firmware.sh` — compiles the real `src/main.cpp` and `src/lora.cpp` against `tools/stubs/` and writes one PNG per screen, including Polish variants, so a layout can be looked at with no device attached.
- `tools/gen_glyphs.py --check` — fails if `src/glyphs.h` drifts from the table it is generated from.

## Not verified

The new interface and the accented glyphs have **not** been run on hardware. They are verified by the tests above, by a host compile of the real sources, and by inspecting every rendered screen; what remains between a render and the device is the panel's own font metrics and M5GFX's text-colour handling.

Everything else keeps the beta.1 status: LoRa has never carried a frame between two devices, the seven themes and the About screen have never been flashed, and the classic Cardputer has never been run at all. `STATUS.md` lists each item.

## Image

| Field | Value |
| --- | --- |
| File | `PocketChat-Cardputer-ADV.bin` (app-only) |
| Version | 2.6.0-beta.2 — shown as `v2.6.0-beta.2 / BETA` on the About screen |
| Size | 1,126,512 bytes |
| SHA-256 | `b78b03d5ec6a06bb8f844f4bfb9e4354724df2260c3ea1782cc35a5810d44445` |

Built by the **Refresh release artifacts** workflow from the same commit, which also refuses to publish an image that does not embed the version string from `src/main.cpp`. 1,072 bytes larger than beta.1 (1,125,440 bytes): the accent glyph table, the shared UI layer, and the translations for the redesigned labels.

## Licence

MIT, © 2026 Jacobikson.
