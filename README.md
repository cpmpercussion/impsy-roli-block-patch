# Lightpad Block × IMPSY experiments

[Littlefoot](https://weareroli.github.io/BLOCKS-SDK/the_littlefoot_language.html)
patches for the **ROLI Lightpad Block** that turn its touch surface into a MIDI
controller for [IMPSY](https://github.com/cpmpercussion/impsy) MDRNN models, with
the model's call-and-response drawn back onto the pad.

## Patches

### `impsy-8dim-quad-pads.littlefoot` — 8-dimension quad-pad controller

Splits the 15×15 surface into four quadrants, each an independent XY pad, giving
an **8-channel controller** for the 8-dim IMPSY model. The multi-dimensional
successor to the XYZ patch below. Loaded via `IMPSY-8dim-QuadPads.lfproject`.

### `XYZ-pad-with-feedback.littlefoot` — original 4-dim controller

The earlier single-touch XYZ controller (X = CC113, Y = CC114, Z/pressure =
CC115, channel 1), with feedback on the same CCs. Drives a 4-dim IMPSY mapping
from one finger. Copied from `../impsy/examples/midi_controllers/`. Loaded via
`LightPadBlock_XYZ_io.lfproject`.

## Files

| File | Purpose |
|------|---------|
| `impsy-8dim-quad-pads.littlefoot` | 8-dim quad-pad Littlefoot source. |
| `IMPSY-8dim-QuadPads.lfproject` | Dashboard wrapper for the 8-dim patch. |
| `XYZ-pad-with-feedback.littlefoot` | Original 4-dim XYZ Littlefoot source. |
| `LightPadBlock_XYZ_io.lfproject` | Dashboard wrapper for the XYZ patch. |

---

## 8-dim quad-pad controller — details

## The idea: 4 XY pads = 8 dimensions

The 15×15 surface is split into four quadrants. Each quadrant is an independent
XY pad, so one finger produces two continuous values. Four quadrants give eight
dimensions, and the Lightpad's multitouch lets you drive all four at once with
both hands.

```
        X →            X →
   ┌──────────┬──────────┐
 Y │  TL      │  TR      │
 ↑ │ CC13 CC14│ CC15 CC16│   (dims 1-2)   (dims 3-4)
   ├──────────┼──────────┤
 Y │  BL      │  BR      │
 ↑ │ CC17 CC18│ CC19 CC20│   (dims 5-6)   (dims 7-8)
   └──────────┴──────────┘
```

Within each quadrant, **X** (horizontal) is the even CC and **Y** (vertical,
inverted so up = higher) is the odd CC. Defaults are **CC 13–20 on channel 1**,
which matches IMPSY's built-in 8-dim input mapping (`aicU6MIDIProDefault()` in
`../impsy-auv3/IMPSYExtension/Common/MIDIMapping.swift` — the nanoKONTROL config).

## Feedback ("io")

IMPSY's generated response is read back in and drawn as a second-colour pressure
point per quadrant, so you see the model's predicted XY alongside your own touch.
This mirrors the `addFeedbackPressurePoint` mechanism of the original XYZ script.

**Interim mapping (no IMPSY config required).** IMPSY-AUv3 can't yet send a
per-device output mapping back to the Block, so the patch decodes IMPSY-AUv3's
**default 8-dim output** directly (`aicU6MIDIProDefault()` in
`../impsy-auv3/IMPSYExtension/Common/MIDIMapping.swift`):

| Quadrant | X feedback | Y feedback |
|----------|-----------|-----------|
| Top-left | note-on ch 1 (note number = value) | CC 1, ch 11 |
| Top-right | note-on ch 2 | CC 2, ch 11 |
| Bottom-left | note-on ch 3 | CC 3, ch 11 |
| Bottom-right | note-on ch 4 | CC 4, ch 11 |

Note that the call-and-response path encodes a note dimension's value into the
**note number** (velocity is fixed at 64), so the X feedback reads the note
number, not velocity. Toggle the whole thing off with `Show feedback`.

**Layering vs. MIDI Thru.** IMPSY-AUv3 runs with `input_thru` on for live
performance, so every touch is immediately echoed back through the output
mappings — a feedback dot would otherwise land exactly on your own finger and
hide it. To avoid this, feedback is drawn as a crisp marker *underneath* the
touch pressure map (`drawFeedbackMarkers()` runs before `drawPressureMap()` in
`repaint()`). Result: where the model just echoes your touch, red paints over
blue; where the model's response diverges from your finger, the blue marker
shows through. The Block can't distinguish a thru-echo from a genuine response
(same MIDI), so this layering is the fix rather than filtering.

> When IMPSY-AUv3 gains per-device output mappings, this can move to a clean
> dedicated CC block (e.g. 113–120) — see git history for that earlier version.

## Configurable variables (in Dashboard)

| Variable | Default | Notes |
|----------|---------|-------|
| Input base CC | 13 | Axes use base … base+7. |
| Send MIDI channel | 1 | Channel the 8 input CCs go out on. |
| Show feedback | on | Draw IMPSY's response (default-output decoder). |
| Touch / Feedback / Background / Grid colours | — | Cosmetic. |

## Loading onto the Block

1. Open **ROLI Dashboard** (or BLOCKS Dashboard) with the Lightpad connected.
2. Open `IMPSY-8dim-QuadPads.lfproject`, or paste the `.littlefoot` source into
   a new script.
3. Upload to the Block. Adjust the variables in the right-hand panel if needed.

## IMPSY AUv3 configuration

In the IMPSY AUv3 plugin's mapping editor (or its TOML):

- **Input** (dims 1–8): Control Change, channel 1, CC **13, 14, 15, 16, 17, 18,
  19, 20**. This is already the bundled default for the 8-dim model.
- **Output** (dims 1–8): leave at the **bundled default** — note-on on channels
  1–4 and CC 1–4 on channel 11. The patch's feedback decoder already matches it,
  so **no output reconfiguration is needed**.

Both input and output work out of the box with the bundled 8-dim defaults.

## More than 8 dimensions (future)

The quadrant scheme tops out at 8 (4 pads × XY). To go higher without shrinking
the pads:

- **Add Z (pressure)** per quadrant → 12 dims (XYZ × 4), as the original script
  used Z. Cheap to add: send a third CC from `z` in `handleTouch`.
- **Bank / page toggle** — reserve a corner tap to switch the quadrants between
  dim banks 1–8 / 9–16, lighting the grid differently per bank.
- **Mode side-button** on the Block to cycle layouts.

Z-per-quadrant is the natural next step and keeps the one-finger-per-pad feel.

## Uploading without ROLI Dashboard

[`cli/`](cli/) contains **lf-upload**, a macOS command-line tool that compiles
and uploads a `.littlefoot` file straight to a connected Block using the
open-source BLOCKS SDK — no Dashboard, and no copying into
`~/Documents/ROLI/Littlefoot/`. With `--save` it persists the patch to the
Block's flash:

```sh
cd cli && make
./lf-upload ../impsy-8dim-quad-pads.littlefoot --save
```

It replicates Dashboard's `<metadata>` variable handling so these patches
compile headlessly. See [cli/README.md](cli/README.md) for build details and
current caveats (not yet hardware-tested).

## See also

- [WeAreROLI/Littlefoot-Examples](https://github.com/WeAreROLI/Littlefoot-Examples)
  — ROLI's official Littlefoot example scripts.
- [The Littlefoot Language](https://weareroli.github.io/BLOCKS-SDK/the_littlefoot_language.html)
  and [Littlefoot Functions reference](https://weareroli.github.io/BLOCKS-SDK/group__LittleFootFunctions.html).
