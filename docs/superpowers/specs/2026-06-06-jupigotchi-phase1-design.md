# Jupigotchi Phase 1 — Hardware Test Code Design

Date: 2026-06-06
Status: **SUPERSEDED 2026-06-06** — Phase 1 is bypassed; we are going directly to Phase 2 gameplay.  This document is retained as the architectural reference for the shared modules (`jupi_pins.h`, `jupi_display.h`, `jupi_leds.h`, `jupi_buttons.h`, `jupi_eeprom.h`, `jupi_anim.h`, `jupi_visuals.h`) and the bitmap pipeline, all of which Phase 2 reuses.  See `Jupigotchi.md` for the active scope (no Bored mood, no Look-Up action frame).
Source spec: [`Jupigotchi.md`](../../../Jupigotchi.md)

## Goal

Ship a single Arduino sketch that loads onto the ATTINY1614-based SAINTCON MiniBadge and proves out every hardware subsystem (LEDs, OLED, capacitive touch, EEPROM) while also producing the complete Pwnagotchi-style art (all bitmap frames) that Phase 2 will ship on top of.

Phase 1 is feature-complete when:
1. A clean flash brings the badge into a deterministic, auto-cycling demo that exercises each subsystem at least once.
2. Every final-art bitmap from the spec (3 moods × 4 frames + 3 interactions × 3 frames + 4 hatch + 2 pre-hatch bounce) lives in `jupi_visuals.h` in its final encoding.
3. Phase 2 can include `jupi_*.h` without modification and start adding gameplay.

## Target hardware

ATTINY1614 (megaAVR-0) with a SAINTCON MiniBadge breakout:

| Resource    | Budget |
|-------------|--------|
| Flash       | 16 KB  |
| SRAM        | 2 KB   |
| EEPROM      | 256 B  |

Toolchain: Arduino IDE with the megaTinyCore board package. U8g2 library for the OLED; `U8G2_SSD1306_64X32_1F_F_SW_I2C` is the required driver variant.

Pin assignments (from `Jupigotchi.md`, repeated here for the implementation):

| Function | Pin   | Notes |
|----------|-------|-------|
| OLED SDA | PB1   | Software I2C |
| OLED SCL | PA3   | Software I2C |
| LED1 (left)   | PA2 | Active-high amber |
| LED2 (center) | PA6 | Active-high amber |
| LED3 (right)  | PA1 | Active-high amber |
| BTN1 (left, MODE)   | PA4 | Capacitive touch, internal pullup |
| BTN2 (right, SELECT) | PA5 | Capacitive touch, internal pullup |

## File layout

Single Arduino sketch with purpose-built header modules. Phase 2 reuses the same headers unchanged.

```
builds/
└── Jupigotchi_Test/
    ├── Jupigotchi_Test.ino   # entry, mode dispatcher, auto-cycle loop
    ├── jupi_pins.h           # central pin map (source of truth)
    ├── jupi_display.h        # U8g2 init + drawing helpers (centered text, bars, footer)
    ├── jupi_leds.h           # LED on/off + named blink patterns
    ├── jupi_buttons.h        # capacitive touch read, auto-baseline, debounce
    ├── jupi_eeprom.h         # tiny pattern read/write/verify for Phase 1; Phase 2 owns save format
    └── jupi_visuals.h        # all bitmaps in PROGMEM + frame index tables
```

Why headers and not `.cpp`/`.h` pairs: the Arduino IDE flattens loose `.cpp` files in unintuitive ways with megaTinyCore. Header-only modules with `static inline` functions compile cleanly and let the linker drop anything unused, which matters at 16 KB.

## Memory budget

The constraint that drives most design decisions. Quick estimate:

| Item | Bytes |
|------|-------|
| 12 mood frames @ 256 B (in PROGMEM) | 3072 |
| 9 interaction frames @ 256 B | 2304 |
| 4 hatch frames @ 256 B (frame 4 = pointer to Happy[0]) | 768 |
| 2 pre-hatch egg bounce frames @ 256 B | 512 |
| Mini-Juppy for status screen (~16×12) | 24 |
| **Bitmap total (PROGMEM)** | **~6680** |
| U8g2 `_F_` framebuffer (SRAM) | 256 |
| Code (estimated) | ~7000 |
| Globals / runtime state | ~200 |

Comfortable inside 16 KB / 2 KB. The hatch sequence frame 4 reuses Happy[0]'s pointer rather than duplicating the bitmap, saving 256 B.

## Test program behavior

**Auto-cycle "demo" mode.** Power-on runs the six tests sequentially behind a short title card (1.5 s per card). Each test holds for a fixed duration; the next title card auto-advances.

**Universal in-test controls (consistent across every test):**

| Input | Action |
|-------|--------|
| `MODE` tap (BTN1) | Skip to next test |
| `SELECT` tap (BTN2) | Replay current test from start |
| Both held ~1 s | Restart cycle from test #1 |

Every screen draws a small footer `[N/6] TESTNAME` so the user always knows where they are.

### The six tests

| # | Test | Duration | What it does |
|---|------|----------|--------------|
| 1 | Boot self-test | ~3 s | I2C bus scan (look for OLED at 0x3C), EEPROM read sentinel byte, print PASS/FAIL per check |
| 2 | LED test | ~8 s | Each LED solo (L→C→R, 500 ms each), then the three named patterns from the spec: Training (L→R fill, 250 ms), Patching (outer↔center, 400 ms), Hacking (random no-repeat, 250 ms) |
| 3 | Full screen test | ~5 s | All-on, all-off, checkerboard, vertical sweep, horizontal sweep, burn-in test card (corners + center reticle + 8-step grayscale ramp via dithering) |
| 4 | Button tuning | ~30 s | Auto-baseline on entry, then live diagnostic: raw ADC value, live horizontal bar per pad, threshold line, tick mark per detected press |
| 5 | EEPROM test | ~3 s | Writes a 16-byte known pattern at offset 240, reads back, verifies; prints PASS or first-failing offset. Stays out of the bottom 240 B (Phase 2's save area) |
| 6 | Animation viewer | ~60 s | Cycles every animation in sequence: pre-hatch bounce (2 frames, 4 cycles) → hatch (4 frames once) → Happy 4-frame loop with action-frame timing → Bored loop → Sad loop → Hacking 3-frame loop → Patching → Training |

The boot self-test and EEPROM test are additions to the spec's four bullets, justified because (a) they're cheap, (b) they prove the Phase 2 substrate (I2C reliability, EEPROM save format) before we build on it.

## Module responsibilities

### `jupi_pins.h`
Single header with `#define`s for every pin. No other module hardcodes pin numbers.

### `jupi_display.h`
- `display_init()` — constructs U8g2 driver with software I2C on the spec'd pins
- `display_clear()`, `display_send()` — convenience wrappers
- `draw_centered_text(y, str)` — centers an Arduino-string on the 64-wide screen
- `draw_progress_bar(x, y, w, h, value, max)` — used by Status screen and button-tuning live bars
- `draw_footer(testN, total, label)` — bottom-row test-number footer
- `draw_bitmap(x, y, bmp)` — wraps `u8g2.drawXBMP` on a PROGMEM bitmap

### `jupi_leds.h`
- `leds_init()` — sets pin modes
- `led_set(idx, on)` — single LED control
- `leds_all_off()`
- `leds_pattern_training()`, `leds_pattern_patching()`, `leds_pattern_hacking()` — each plays its named pattern once (caller loops if desired). Non-blocking versions take a step index so the caller can interleave display updates.

### `jupi_buttons.h`
- `buttons_init()` — configures PA4/PA5 as analog inputs with internal pullup for capacitive sensing
- `buttons_calibrate()` — samples ~50 readings with no touch to set per-pad baseline; ~1 s
- `buttons_raw(idx)` — current ADC reading on a pad
- `buttons_pressed(idx)` — debounced edge-detected press (returns true once per press)
- `buttons_held(idx, ms)` — true after a pad has been continuously above threshold for `ms`

Capacitive read implementation: the ATTINY1614 has no hardware touch peripheral. We use the standard high-impedance discharge technique — set the pin as output-low briefly to discharge, then switch to input with pullup and measure the ADC value as the pin charges. A finger near the pad slows the charge curve. Threshold = baseline minus a tuned delta.

### `jupi_eeprom.h`
- `eeprom_test_pattern_write()`, `eeprom_test_pattern_verify()` — Phase 1 helpers used only by the EEPROM test
- Reserves bytes 240–255 for the Phase 1 test pattern; bytes 0–239 stay untouched for Phase 2

### `jupi_visuals.h`
All bitmaps in PROGMEM using the XBMP byte layout U8g2 expects. Each row of 64 pixels packs into 8 bytes; each frame = 256 bytes.

Public layout:

```c
extern const uint8_t happy_frames[4][256] PROGMEM;
extern const uint8_t bored_frames[4][256] PROGMEM;
extern const uint8_t sad_frames[4][256]   PROGMEM;
extern const uint8_t hack_frames[3][256]  PROGMEM;
extern const uint8_t patch_frames[3][256] PROGMEM;
extern const uint8_t train_frames[3][256] PROGMEM;
extern const uint8_t hatch_frames[3][256] PROGMEM;  // frame 4 is happy_frames[0]
extern const uint8_t egg_bounce[2][256]   PROGMEM;
extern const uint8_t mini_juppy[24]       PROGMEM;  // status-screen icon
```

Index helpers (so the animation viewer doesn't hardcode pointer math):

```c
const uint8_t* mood_frame(MoodId m, uint8_t i);
const uint8_t* interaction_frame(InteractionId i, uint8_t f);
```

Bitmap generation: the JS pixel-drawing functions used in the brainstorming browser session encode the final art. The implementation step ports those functions to a small Python (or Node) script that writes `jupi_visuals.h` deterministically. The art is "data" — we should never hand-pixel rows of hex into the header.

## Character / art spec

Pulled from the approved browser mockups, recorded here so the implementation has a single reference.

### Body geometry
- 34 px wide × 24 px tall squircle (rounded rectangle, corner radius `8`)
- Centered: top-left at (15, 4), bottom-right at (48, 27)
- 2 px thick outline, hollow interior
- Face center at (32, 16)

### Background
Three 5-pixel cross "stars" (center + 4 arms), drawn on every frame at:
- (4, 5), (59, 6), (58, 27)

### Eye library
- **Goggle (default, happy)**: filled circle radius 3 at (FACE_CX ± 6, FACE_CY − 2). Single white highlight pixel at (cx−1, cy−1). Bridge: horizontal line between inner edges at FACE_CY − 2.
- **Blink**: 5-pixel horizontal line where each goggle was, plus 1-pixel "lid drop" at outer edges.
- **Bored**: goggle base with the top 2 rows cleared and a heavy lid bar drawn at FACE_CY − 3.
- **Sad**: smaller goggle (radius 2) sitting 1 px lower, plus drooping outer-eyelid pixels.
- **Sunglasses (Hacking)**: two 7×5 rectangular lenses with 1 px frame, solid black fill, 1 px bridge, temple arms extending to the body interior edge.
- **Sunglasses (Training)**: same outline, no fill in frame 1, interlaced (checkerboard) fill from the bottom half in frame 2, fully interlaced in frame 3.

### Mouth library
- Smile: 7-pixel arc — `(cx−3, cy+4), (cx−2, cy+5), (cx−1..cx+1, cy+5), (cx+2, cy+5), (cx+3, cy+4)`
- Flat (bored): horizontal line `(cx−3..cx+3, cy+5)`
- Frown (sad): vertical mirror of smile around y=cy+5
- Smug (hacking): flat line with one extra pixel curling up at the right end

### Look-direction
- Look-left: both goggles shift `dx = −2`; highlight flips to the right side (`hlDx = +1`)
- Look-up: both goggles shift `dy = −1`; bridge omitted
- Look-right (Patching only): `dx = +2`; highlight on the left (`hlDx = −1`)

### Hacking binary rain
- Four scrolling columns: `x = 1, 8, 52, 59`
- Each column: 3 px tall × 3 px wide digit slots at vertical pitch 4 px
- Glyphs: `0` = hollow 3×3 box; `1` = vertical bar with serifs
- Per-frame digit value picked deterministically from `hash(col, slot, frame)` so the cascade looks busy but reproducible
- Vertical scroll offset advances 5 px per frame; the column wraps within 32 px viewport

### Patching orbit
- Six single pixels on an ellipse around the body: `cx=32, cy=16, rx=22, ry=14`
- Rotates ~20° per frame; dots that would land inside the body bounding rect are skipped

### Training inflow
- Three frames place dots at decreasing distance from the body edge on both sides
- Sunglasses fill state advances `empty → half (interlaced from row 3) → full (interlaced from row 1)`

### Egg
- Quasi-elliptical outline: 24 px wide × 28 px tall, centered at (32, 16)
- 2 px thick outline; top half slightly rounder than the bottom (`rxTop=12, rxBot=11, ryTop=14, ryBot=13`)
- Bounce: frame B shifts cy by +2 px

### Hatch
1. Two short hairline cracks near the top of the egg
2. Branching crack network across the upper half (5 zigzag polylines)
3. Upper shell removed in an arc, jagged rim re-drawn pixel-by-pixel; small floating shell fragments at (20,4), (31,1), (44,5); 4-pixel eye-peek visible through the gap
4. Reuse `happy_frames[0]` pointer

## Capacitive touch implementation detail

Per-loop sequence for each pad:

1. Set pin as output, drive low for ~10 µs to discharge.
2. Switch to input with internal pullup enabled.
3. Read the ADC `count` cycles later (start with `count = 4`; tune via the diagnostic).
4. Lower ADC value = more capacitance present = touch detected.

Baseline calibration: on entering the button test (and on boot for the auto-cycle), sample 50 readings with no touch, take the median, store as `baseline[pad]`. Threshold = `baseline[pad] − DELTA`, where DELTA is shown on screen and adjustable in the diagnostic by holding `MODE`.

Debounce: a press fires once when the reading crosses below threshold; release re-arms after 50 ms above threshold.

## Animation timing reference

| Animation | Frame | Hold |
|-----------|-------|------|
| Mood: Forward (primary) | 1 | held until action triggers |
| Mood: Blink | 2 | 250 ms (fast flash) |
| Mood: Look-Left | 3 | 1–2 s (random in range) |
| Mood: Look-Up | 4 | 1–2 s (random in range) |
| Interaction: any frame | 1–3 | 250 ms (Hacking), 400 ms (Patching, Training) |
| Pre-hatch bounce | 1–2 | 400–600 ms |
| Hatch frame 1 | — | 500 ms |
| Hatch frame 2 | — | 500 ms |
| Hatch frame 3 | — | 600 ms |
| Hatch frame 4 | — | 1 s, then loop into Happy |

The Phase 1 animation viewer plays each mood for ~6 s (two cycles through actions), then advances.

## Acceptance criteria

1. Sketch compiles cleanly for ATTINY1614 in Arduino IDE with megaTinyCore selected.
2. Flash usage reported by the IDE is ≤ 14 KB (1 KB headroom).
3. SRAM usage reported is ≤ 1.5 KB.
4. On power-on, the title card for test #1 appears within 500 ms.
5. All six tests run to completion in the auto-cycle without manual input.
6. The animation viewer displays all 27 art frames + the 2 pre-hatch + the 4 hatch frames.
7. Pressing MODE skips between tests reliably from any test screen.
8. The button-tuning test shows live raw ADC values that visibly change when the pads are touched.

## Out of scope (deferred to later phases)

- Real gameplay state (happiness/training/experience counters)
- EEPROM save format (Phase 2 owns bytes 0–239)
- Idle / menu navigation outside of the test cycle
- Status screen real wiring to game state (Phase 1 may stub it with fake values to exercise the bar-drawing code)
- Real-time mood selection by happiness level (Phase 1 just cycles through every mood)
- Action-frame randomness logic — Phase 1 plays them in fixed sequence for QA reasons

## Open follow-ups noted during brainstorming

- Hatch frames may be revisited; current art is acceptable but not final-final.
- If the binary "rain" feels too dense at native size on real hardware, halve the columns to two (one per side).
- If touch sensitivity is consistently noisy, switch to a 3-sample median per read rather than a single ADC read.
