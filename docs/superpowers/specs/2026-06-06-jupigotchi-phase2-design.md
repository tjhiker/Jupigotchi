# Jupigotchi Phase 2 — Gameplay Sketch Design

Date: 2026-06-06
Status: Ready for implementation planning
Source spec: [`Jupigotchi.md`](../../../Jupigotchi.md) (current, post-cuts: no Bored, no Look-Up, no Hatch, 32×32 moods)
Supersedes: Phase 1 spec at `docs/superpowers/specs/2026-06-06-jupigotchi-phase1-design.md` (bypassed)

## Goal

Ship the actual gameplay firmware on the SAINTCON MiniBadge (ATtiny1614). On boot the badge enters Mood Mode showing Juppy in the Happy primary frame. A `MODE` tap opens a 6-item action menu (Train / Hack / Patch / Status / Sleep / Reset). Each action drives the corresponding LED + animation, mutates game state, and saves to EEPROM. Happiness decays over time and changes the mood. Reaching Experience 20 locks Juppy at Happy permanently.

Phase 2 is feature-complete when:
1. The badge compiles cleanly for ATtiny1614 (megaTinyCore) inside the 16 KB flash budget.
2. All seven app states behave per spec on real hardware.
3. State persists across power cycles.
4. Reaching Experience 20 visibly locks Juppy in Happy mood and stops decay.

## Build delivery

Same workflow as Phase 1: no local Arduino toolchain. Each iteration ships as a zip in `builds/Jupigotchi/Jupigotchi_<tag>.zip`; the user flashes from a separate Arduino-IDE machine and reports observations.

## Hardware (unchanged)

ATtiny1614 + SSD1306 64×32 OLED + 3 LEDs + 2 capacitive touch pads. Pins as defined in `jupi_pins.h` (carried over from Phase 1, unmodified).

| Resource | Budget |
|----------|--------|
| Flash    | 16 KB  |
| SRAM     | 2 KB   |
| EEPROM   | 256 B  |

## File structure

New sketch folder, parallel to the Phase 1 test build (which stays in place as a historical reference):

```
builds/
└── Jupigotchi/
    ├── Jupigotchi.ino        # main loop + AppState switch + setup()
    ├── jupi_pins.h           # (reused from Phase 1, unchanged)
    ├── jupi_display.h        # (reused, unchanged)
    ├── jupi_leds.h           # (reused, unchanged)
    ├── jupi_buttons.h        # (reused, unchanged)
    ├── jupi_eeprom.h         # extended: state_save/state_load for game state
    ├── jupi_anim.h           # (reused, unchanged)
    ├── jupi_state.h          # NEW: GameState struct + decay + mood selector
    ├── jupi_text.h           # NEW: fmt helpers + 3×5 micro-font for bar labels
    └── jupi_visuals.h        # regenerated: 32×32 moods, no hatch, no Bored, no Look-Up
```

## State machine

```c
enum AppState : uint8_t {
  STATE_MOOD,           // pet animating (default + fallback after every action)
  STATE_MENU,           // carousel of 6 actions
  STATE_INTERACTION,    // playing Train / Hack / Patch animation
  STATE_NEED_TRNG,      // brief "NEED 20" / "NEED 4" flash
  STATE_STATUS,         // status screen (exits on SELECT)
  STATE_SLEEP,          // blank screen + decay paused
  STATE_CONFIRM_RESET   // Y/N prompt before wiping state
};

static AppState g_appState = STATE_MOOD;
```

Single `switch (g_appState)` in `loop()`. Each branch has a state-tick function (`tick_mood`, `tick_menu`, etc.). State transitions are explicit; no nested polling.

**Universal idle timer** — any state that auto-returns to Mood (`MENU`, `STATUS`, `NEED_TRNG`) uses `millis() - g_stateEntryMs > kStateTimeoutMs[g_appState]` to detect timeout. Idle timers reset to `millis()` on each user input event in that state.

## EEPROM layout

| Byte | Field | Range | Notes |
|------|-------|-------|-------|
| 0 | `magic` | `0xA5` = initialized, `0xFF` = first boot | Single sentinel byte |
| 1 | `happiness` | 1..20 | |
| 2 | `training` | 0..20 | |
| 3 | `experience` | 0..20 | Locked Happy is derived: `experience == 20` |
| 4..255 | reserved | — | Untouched in Phase 2 |

**Save** writes bytes 0..3 (4 bytes per save). **Load** reads the same. Endurance: ~5 saves/day × 365 days × 50 years ≈ 91 k writes — comfortably within the 100 k cycles/byte AVR-0 EEPROM rating.

## GameState

```c
struct GameState {
  uint8_t  happiness;     // 1..20
  uint8_t  training;      // 0..20
  uint8_t  experience;    // 0..20
  uint32_t lastDecayMs;   // millis() of last decay tick — RAM only, resets on power cycle
};

static GameState g_state;

inline bool state_locked_happy() { return g_state.experience >= 20; }
```

**First-boot init** (in `setup()` when `magic != 0xA5`):

```c
g_state.happiness = 20;
g_state.training = 0;
g_state.experience = 0;
state_save();
```

**Decay tick** (called every loop iteration):

```c
constexpr uint32_t DECAY_INTERVAL_MS = 600000UL;  // 10 minutes

inline void state_tick_decay(uint32_t nowMs) {
  if (state_locked_happy()) return;
  if (g_appState == STATE_SLEEP) return;
  if (g_state.happiness <= 1) return;
  if (nowMs - g_state.lastDecayMs < DECAY_INTERVAL_MS) return;
  g_state.happiness--;
  g_state.lastDecayMs = nowMs;
  // intentionally NOT saved — decay is transient
}
```

**Mood selector** (recomputed each frame):

```c
enum MoodId : uint8_t { MOOD_HAPPY, MOOD_SAD };

inline MoodId state_current_mood() {
  if (state_locked_happy()) return MOOD_HAPPY;
  return (g_state.happiness >= 5) ? MOOD_HAPPY : MOOD_SAD;
}
```

## Mood Mode (`STATE_MOOD`)

**Default behavior** — Juppy in the Forward frame of the current mood, rendered as a 32×32 bitmap drawn at offset `(x=16, y=0)` so it lands centered on the 64×32 OLED.

**Action-frame schedule:** every render tick, with probability `1/N` where `N` is derived from a uniform `random()` call, switch from Forward to either Blink (250 ms) or Look-Left (1–2 s, random in range). Concretely:

```c
constexpr uint16_t ACTION_FRAME_MIN_INTERVAL_MS = 4000;   // earliest random trigger
constexpr uint16_t ACTION_FRAME_MAX_INTERVAL_MS = 10000;  // latest random trigger
// On Forward state entry, roll nextActionMs = millis() + random(MIN, MAX).
// When millis() >= nextActionMs:
//   - 70% chance Blink (250 ms hold, then back to Forward and re-roll)
//   - 30% chance Look-Left (random 1000..2000 ms, then back to Forward and re-roll)
```

The action-frame state and `nextActionMs` are tracked in a small `MoodAnimState` struct in the .ino. Forward frame is the constant fallback.

**Mood transitions:** if `state_current_mood()` changes between renders (decay crossed 5, or interaction pushed it back over), the animation snaps to the new mood's Forward frame and re-rolls the action-frame timer.

**Inputs:** MODE tap → `transition(STATE_MENU)`. SELECT tap → ignored.

## Menu (`STATE_MENU`)

**Layout: single-item carousel** at native size:

```
< TRAIN >
   1/6
```

Centered horizontally. Action label uses 4×6 font; "1/6" page indicator below in same font.

**Menu items in order:**

| Index | Label   | Action |
|------:|---------|--------|
| 0     | `TRAIN`  | Interaction: Training |
| 1     | `HACK`   | Interaction: Hacking (requires training ≥ 20) |
| 2     | `PATCH`  | Interaction: Patching (requires training ≥ 4) |
| 3     | `STATUS` | → `STATE_STATUS` |
| 4     | `SLEEP`  | → `STATE_SLEEP` |
| 5     | `RESET`  | → `STATE_CONFIRM_RESET` |

**Entry:** menu always opens highlighted on `TRAIN` (index 0). State entry resets `g_menuIdx = 0`.

**Inputs:**
- `MODE` tap → `g_menuIdx = (g_menuIdx + 1) % 6`, re-render, reset idle timer.
- `SELECT` tap → dispatch the highlighted action (see below).
- Idle 10 s → `transition(STATE_MOOD)`.

**SELECT dispatch:**

```c
switch (g_menuIdx) {
  case 0: start_interaction(INTERACTION_TRAIN);  break;
  case 1:
    if (g_state.training >= 20) start_interaction(INTERACTION_HACK);
    else transition_to_need_trng(20);
    break;
  case 2:
    if (g_state.training >= 4) start_interaction(INTERACTION_PATCH);
    else transition_to_need_trng(4);
    break;
  case 3: transition(STATE_STATUS); break;
  case 4: enter_sleep(); break;
  case 5: transition(STATE_CONFIRM_RESET); break;
}
```

## Interactions (`STATE_INTERACTION`)

Three interaction kinds. Each plays its 3-frame bitmap loop for **2 cycles** (≈ 1.5–2.4 s depending on per-frame timing) while driving its LED pattern. After 2 cycles the state mutates `g_state`, `state_save()` writes EEPROM, and `transition(STATE_MOOD)` returns to mood.

| Interaction | Frame timing | LED pattern | Effect on state |
|-------------|--------------|-------------|-----------------|
| `TRAIN`     | 400 ms/frame | Training (L→R fill, 4 steps × 250 ms) | `happiness = min(20, happiness + 2)`; `training = min(20, training + 4)` |
| `HACK`      | 250 ms/frame | Hacking (random no-repeat, 250 ms steps) | `happiness = 20`; `experience = min(20, experience + 2)`; `training -= 20` |
| `PATCH`     | 400 ms/frame | Patching (outer↔center, 400 ms steps) | `happiness = min(20, happiness + 8)`; `experience = min(20, experience + 1)`; `training -= 4` |

User inputs during INTERACTION are **ignored** — the animation runs to completion. This keeps the interaction visually intact and saves code (no mid-interaction cancel logic).

**Locked Happy effect:** when `experience >= 20`, interactions still play their animations and LED patterns (visual feedback for the user) but the state mutation block is skipped — happiness and experience are pinned, training still decrements normally.

## NEED_TRNG flash (`STATE_NEED_TRNG`)

When the user picks Hack or Patch without enough training, the menu transitions to `STATE_NEED_TRNG` with `g_needAmount` set to 20 or 4.

**Render:** Centered text `NEED 20` or `NEED 4` in 4×6 font, ~1.5 s. Idle timeout returns to `STATE_MENU` with the same `g_menuIdx` preserved (so the user can keep their place in the carousel).

Inputs ignored during the flash.

## Status screen (`STATE_STATUS`)

**Layout (v2):** Mini-Juppy upper-left, name "JUPPY" with 1-px char spacing to its right, three bars labeled with 3×5 micro font.

```
[mini]  JUPPY        ← y=3..8 (4×6 + kerning)
        ← y=11..13 unused (visual break)
MOOD  ▮▮▮▮▮▮▮▮▮▮     ← label y=14..18 (3×5), bar y=15..16 (2 px)
TRNG  ▮▮▮▮▮▯▯▯▯▯     ← label y=20..24, bar y=21..22
EXPR  ▮▮▮▮▮▮▮▯▯▯▯▯   ← label y=26..30, bar y=27..29 (3 px)
```

Bar width: 46 px (`x=18..63`). Label area: `x=0..16`.

**3×5 micro font** — hand-coded bitmap table in `jupi_text.h` for these chars only: `M O D T R N G E X P`. Each glyph is 3 wide × 5 tall, packed as `uint8_t[5]` (top 3 bits of each byte = pixel row). Total static cost: 10 chars × 5 bytes = 50 B for the glyph table, plus ~60 B of decoder + `draw_tiny_text()` function = **~110 B**, well below the ~350 B cost of pulling in a second U8g2 font.

**Inputs:**
- `SELECT` tap → `transition(STATE_MOOD)`.
- `MODE` tap → ignored (no menu nav from status).
- Idle 10 s → `transition(STATE_MOOD)`.

## Sleep (`STATE_SLEEP`)

**Entry:** `state_save()`, then `display_clear() + display_send()` to blank the OLED, then `transition(STATE_SLEEP)`.

**Behavior:** Decay paused (the decay function early-returns when state is SLEEP). The MCU stays awake — no low-power sleep — just a "frozen game" with an empty screen.

**Wake:** Any button press (MODE or SELECT) → `transition(STATE_MOOD)`. The first tap is consumed for wake; it does NOT open the menu.

## Reset confirm (`STATE_CONFIRM_RESET`)

**Render:**

```
   RESET PET?
 > NO <    YES
```

(Layout sketch — labels in 4×6 font, currently-highlighted choice wrapped in `> <`.)

`g_resetChoice` defaults to `0` (NO) on state entry.

**Inputs:**
- `MODE` tap → toggle `g_resetChoice` between 0 (NO) and 1 (YES).
- `SELECT` tap → if NO, `transition(STATE_MOOD)`. If YES, wipe state and restart.
- Idle 10 s → return to `STATE_MOOD` (treating timeout as "user backed out").

**Reset action:**

```c
g_state.happiness = 20;
g_state.training  = 0;
g_state.experience = 0;
g_state.lastDecayMs = millis();
state_save();
transition(STATE_MOOD);
```

(EEPROM byte 0 stays `0xA5` — we re-initialize the game state in place, not the "first boot" path.)

## Bitmap generator updates

The Node generator at `tools/gen_visuals/` needs the following changes before any firmware compiles:

1. **`character.mjs`**:
   - Add compact-character helpers: `drawCompactBody(b)` for the 28×22 squircle (r=7) at `(2, 5)..(29, 26)`, `drawCompactEyes(b, dx, hl)` with eye centers at `(11, 14)` and `(21, 14)`, `drawCompactSmile(b)`, `drawCompactFrown(b)`, `drawCompactSadEyes(b, dx)`. Background stars dropped — no `drawBackground` call from compact mood frames.
2. **`moods.mjs`**:
   - Replace 4-frame Happy/Sad with 3-frame variants using the compact helpers: `happyForward`, `happyBlink`, `happyLookLeft`. Same for Sad. Frames are produced as 32-wide × 32-tall buffers (new buffer factory `makeCompactBmp()` in `bitmap.mjs` returning a `Uint8Array(32*32)`).
   - Delete `boredForward`, `boredBlink`, `boredLookLeft`, `boredLookUp`, `happyLookUp`, `sadLookUp`.
3. **`bitmap.mjs`**:
   - Add `makeCompactBmp()` (32×32 buffer). All existing helpers stay 64×32 — interactions still use the original width.
   - Encoder change: `encodeRegion(b, x, y, w, h, stride)` takes an explicit stride argument so it can pack either 32×32 buffers (stride 32) or 64×32 buffers (stride 64).
4. **`frames/hatch.mjs`** → **delete entirely**.
5. **`frames/mini.mjs`** → unchanged (mini-Juppy still used in status screen).
6. **`frames/interactions.mjs`** → unchanged (Hacking / Patching / Training stay 64×32 with binary rain + orbit dots).
7. **`emit.mjs`**:
   - Replace 256-byte `happy_frames[3]` and `sad_frames[3]` with 128-byte versions (32×32 packs to 128 bytes).
   - Drop `egg_bounce` and `hatch_frames` from the emitter completely.
   - Drop `hatch_sequence_frame()` helper.
   - Emit a small `#define HAPPY_FRAME_W 32` / `HAPPY_FRAME_H 32` for the firmware to use.
8. **Snapshots**: delete `bored-*.txt`, `happy-3.txt`, `sad-3.txt`, `egg-*.txt`, `hatch-*.txt`; re-capture `happy-{0,1,2}.txt` and `sad-{0,1,2}.txt` at 32×32.

## Frame timing reference

| Animation | Frame | Hold |
|-----------|-------|------|
| Mood: Forward | 1 | random 4–10 s between action frames |
| Mood: Blink | 2 | 250 ms |
| Mood: Look-Left | 3 | random 1000–2000 ms |
| Mood: action-frame split | — | 70% Blink / 30% Look-Left |
| Interaction: Hacking | 1–3 | 250 ms each, 2 cycles = 1.5 s |
| Interaction: Patching | 1–3 | 400 ms each, 2 cycles = 2.4 s |
| Interaction: Training | 1–3 | 400 ms each, 2 cycles = 2.4 s |
| NEED_TRNG flash | — | 1500 ms |
| Menu carousel | — | static, redraws on MODE tap |
| Status screen | — | static |

## Idle timeouts

| State | Timeout | Action |
|-------|---------|--------|
| `STATE_MENU` | 10 s | → `STATE_MOOD` |
| `STATE_STATUS` | 10 s | → `STATE_MOOD` |
| `STATE_NEED_TRNG` | 1.5 s | → `STATE_MENU` (preserves `g_menuIdx`) |
| `STATE_CONFIRM_RESET` | 10 s | → `STATE_MOOD` |
| `STATE_MOOD`, `STATE_INTERACTION`, `STATE_SLEEP` | none | (driven by other events) |

## Memory budget

Bitmaps (PROGMEM):

| Asset | Frames | Bytes |
|---|---|---|
| Happy mood (32×32) | 3 | 384 |
| Sad mood (32×32) | 3 | 384 |
| Hacking (64×32) | 3 | 768 |
| Patching (64×32) | 3 | 768 |
| Training (64×32) | 3 | 768 |
| Mini-Juppy (16×12) | 1 | 24 |
| **Total bitmap data** | | **~3.1 KB** |

Code (estimated):

| Bucket | Bytes |
|---|---|
| U8g2 library + 4×6 font (single font) | ~4.5 KB |
| Arduino runtime + EEPROM + megaTinyCore | ~4.0 KB |
| Inline modules (display/leds/buttons/eeprom/anim/pins) | ~1.0 KB |
| Menu state machine (carousel render + nav) | ~0.5 KB |
| Status screen render (incl. 3×5 micro font) | ~0.4 KB |
| Interaction handlers + LED orchestration | ~0.5 KB |
| Mood selector + decay + GameState helpers | ~0.3 KB |
| Sleep / reset-confirm / NEED_TRNG | ~0.2 KB |
| Big switch in loop() + setup() | ~0.3 KB |
| `fmt_u16`, `fmt_hex8`, `draw_tiny_text` | ~0.2 KB |
| **Code total** | **~12 KB** |

**Grand total estimate: ~15.1 KB out of 16 KB.** ~900 B headroom. Same number we landed on after the Bored/Look-Up/hatch cuts — the architecture work doesn't move it.

If the actual build comes in over budget, the documented escape hatch is **bitmap RLE compression** on the 3.1 KB of PROGMEM bitmaps — expected to claw back ~1.5 KB if needed.

## Acceptance criteria

1. Sketch compiles cleanly for ATtiny1614 (megaTinyCore) within 16 KB flash and 2 KB SRAM.
2. On a fresh chip, boot → Mood Mode with Juppy showing Happy Forward within 500 ms.
3. MODE in Mood Mode opens the menu carousel; 10 s idle returns to Mood.
4. Each of the six menu actions behaves per the dispatch table above.
5. Hack without 20 training shows "NEED 20" flash for ~1.5 s, returns to menu with `HACK` still highlighted.
6. Training, Hacking, Patching each play their 3-frame loop with the matching LED pattern, then update state and save EEPROM.
7. Status screen renders mini-Juppy + JUPPY + three correctly-filled bars; SELECT returns to Mood.
8. Sleep blanks screen, pauses decay, wakes on any tap (tap consumed, doesn't open menu).
9. Reset shows Y/N prompt with NO default; selecting YES wipes to initial state; selecting NO or timing out leaves state intact.
10. After at least one full happiness decay cycle (10 min) without interaction, happiness has decreased by 1.
11. Reaching Experience 20 (via repeated Hacks) locks Happiness at 20; decay stops; further interactions play visuals but no state changes.
12. Power cycle preserves happiness/training/experience.

## Out of scope (Phase 3+)

- Sound (no buzzer hardware).
- Brightness / contrast settings.
- Multiple pet names (hardcoded "JUPPY").
- Network / wireless features.
- Multi-pet save slots.
- Real low-power sleep with touch wake.
- Bitmap RLE compression — kept as an escape hatch, not done up front. Implement only if the firmware overflows flash.

## Open follow-ups

- If `happy-*.txt` and `sad-*.txt` snapshots at 32×32 look "too compressed" visually, we may need to tune the compact-character geometry (e.g., move eye centers, resize squircle). Captured during generator updates.
- The `random()` PRNG on AVR is deterministic from boot unless seeded — without a real RNG source, mood action-frame timing will be the same on every power-up. Acceptable for Phase 2; Phase 3 could seed from a floating ADC pin.
