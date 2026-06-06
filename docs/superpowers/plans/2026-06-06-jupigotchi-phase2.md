# Jupigotchi Phase 2 Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Ship the actual Jupigotchi gameplay firmware (Mood Mode + 6-action menu + status + sleep + reset) for the SAINTCON MiniBadge ATtiny1614, with persistent state in EEPROM and time-based happiness decay.

**Architecture:** Single-`switch` state machine in one `.ino`, seven app states (`MOOD / MENU / INTERACTION / NEED_TRNG / STATUS / SLEEP / CONFIRM_RESET`). Mood frames are 32×32 bitmaps drawn centered on the 64×32 OLED; interactions stay 64×32. New `jupi_state.h` owns game-state model + decay; new `jupi_text.h` owns formatters + a hand-rolled 3×5 micro font for bar labels. Bitmap generator regenerates `jupi_visuals.h` after the geometry shrink + Bored/Look-Up/Hatch cuts.

**Tech Stack:** Node 18+ for the bitmap generator (existing `tools/gen_visuals/`); Arduino IDE + megaTinyCore + U8g2 for compilation on the user's separate build machine. Reference spec: `docs/superpowers/specs/2026-06-06-jupigotchi-phase2-design.md`.

**Build delivery:** No local Arduino toolchain. Each firmware-affecting task ends with a zip in `builds/Jupigotchi/Jupigotchi_t<N>.zip`. The user flashes from a separate machine and reports observations.

---

## File Structure

```
Jupigotchi/
├── tools/gen_visuals/                      # existing — gets refactored
│   ├── src/
│   │   ├── bitmap.mjs                      # MODIFIED: variable buffer size
│   │   ├── character.mjs                   # EXTENDED: compact 32×32 helpers
│   │   ├── encode.mjs                      # MODIFIED: stride-aware encoder
│   │   ├── emit.mjs                        # MODIFIED: drop hatch, emit 32×32 moods
│   │   ├── snapshot.mjs                    # unchanged
│   │   └── frames/
│   │       ├── moods.mjs                   # REWRITTEN: 3-frame compact moods
│   │       ├── interactions.mjs            # unchanged
│   │       ├── hatch.mjs                   # DELETED
│   │       └── mini.mjs                    # unchanged
│   ├── bin/gen.mjs                         # MODIFIED: drop hatch imports
│   └── test/snapshots/                     # mood snapshots re-captured at 32×32
└── builds/
    └── Jupigotchi/                         # NEW sketch folder, parallel to Jupigotchi_Test/
        ├── Jupigotchi.ino                  # new, owns state machine
        ├── jupi_pins.h                     # copied from Phase 1, unchanged
        ├── jupi_display.h                  # copied from Phase 1, unchanged
        ├── jupi_leds.h                     # copied from Phase 1, unchanged
        ├── jupi_buttons.h                  # copied from Phase 1, unchanged
        ├── jupi_eeprom.h                   # extended: state_save / state_load
        ├── jupi_anim.h                     # copied from Phase 1, unchanged
        ├── jupi_state.h                    # NEW: GameState + decay + mood selector
        ├── jupi_text.h                     # NEW: fmt_u16 + draw_tiny_text (3×5)
        └── jupi_visuals.h                  # REGENERATED with new format
```

---

### Task 1: Variable-size bitmap buffer + stride-aware encoder

**Files:**
- Modify: `tools/gen_visuals/src/bitmap.mjs`
- Modify: `tools/gen_visuals/src/encode.mjs`
- Modify: `tools/gen_visuals/test/bitmap.test.mjs`
- Modify: `tools/gen_visuals/test/encode.test.mjs`

- [ ] **Step 1: Add failing tests for compact buffer + stride**

Append to `test/bitmap.test.mjs`:

```js
import { makeBmp, makeCompactBmp } from '../src/bitmap.mjs';

test('makeCompactBmp returns a 32*32 zero-initialized buffer', () => {
  const b = makeCompactBmp();
  assert.equal(b.buf.length, 32 * 32);
  assert.equal(b.w, 32);
  assert.equal(b.h, 32);
  assert.ok(b.buf.every((v) => v === 0));
});

test('compact bmp px is bounds-checked at 32×32', () => {
  const b = makeCompactBmp();
  b.px(31, 31);          // in bounds
  b.px(32, 31);          // out — should be ignored
  b.px(31, 32);          // out
  assert.equal(b.buf.reduce((s, v) => s + v, 0), 1);
});

test('makeBmp default args still produce a 64×32 buffer', () => {
  const b = makeBmp();
  assert.equal(b.buf.length, 64 * 32);
  assert.equal(b.w, 64);
  assert.equal(b.h, 32);
});
```

Append to `test/encode.test.mjs`:

```js
test('encoding a compact 32×32 buffer uses stride 32', () => {
  const b = makeCompactBmp();
  b.px(0, 0);            // first bit, byte 0, bit 0
  b.px(0, 1);            // first bit of row 1 — should land in byte 4 (32/8 = 4)
  const out = encodeXBMP(b);
  assert.equal(out.length, 32 * 32 / 8);    // 128 bytes
  assert.equal(out[0], 0b00000001);
  assert.equal(out[4], 0b00000001);
});
```

You'll need `makeCompactBmp` in the encode test's import list:
```js
import { makeBmp, makeCompactBmp } from '../src/bitmap.mjs';
```

- [ ] **Step 2: Run tests, verify failures**

```
cd tools/gen_visuals && npm test
```
Expected: 4 new failing tests (`makeCompactBmp not found`, etc.).

- [ ] **Step 3: Refactor `makeBmp` to accept `(w, h)` and update API to use `b.w/b.h`**

Replace `src/bitmap.mjs` `makeBmp` function:

```js
export function makeBmp(w = 64, h = 32) {
  const buf = new Uint8Array(w * h);
  const api = {
    buf,
    w,
    h,
    px(x, y, on = 1) {
      if (x < 0 || x >= w || y < 0 || y >= h) return;
      buf[y * w + x] = on;
    },
    rect(x, y, rw, rh, on = 1) {
      for (let dy = 0; dy < rh; dy++)
        for (let dx = 0; dx < rw; dx++)
          api.px(x + dx, y + dy, on);
    },
    hline(x1, x2, y, on = 1) { for (let x = x1; x <= x2; x++) api.px(x, y, on); },
    vline(x, y1, y2, on = 1) { for (let y = y1; y <= y2; y++) api.px(x, y, on); },
    filledCircle(cx, cy, r, on = 1) {
      for (let dy = -r; dy <= r; dy++)
        for (let dx = -r; dx <= r; dx++)
          if (dx * dx + dy * dy <= r * r) api.px(cx + dx, cy + dy, on);
    },
    filledRoundRect(x, y, rw, rh, r, on = 1) {
      for (let dy = 0; dy < rh; dy++) {
        for (let dx = 0; dx < rw; dx++) {
          let cx2, cy2;
          if (dx < r) cx2 = r; else if (dx >= rw - r) cx2 = rw - r - 1; else cx2 = dx;
          if (dy < r) cy2 = r; else if (dy >= rh - r) cy2 = rh - r - 1; else cy2 = dy;
          const ddx = dx - cx2, ddy = dy - cy2;
          if (ddx * ddx + ddy * ddy <= r * r) api.px(x + dx, y + dy, on);
        }
      }
    },
    thickRoundRect(x, y, rw, rh, r, thickness = 2) {
      api.filledRoundRect(x, y, rw, rh, r, 1);
      api.filledRoundRect(x + thickness, y + thickness,
        rw - 2 * thickness, rh - 2 * thickness,
        Math.max(0, r - thickness), 0);
    },
    line(x1, y1, x2, y2) {
      const dx = Math.abs(x2 - x1), sx = x1 < x2 ? 1 : -1;
      const dy = -Math.abs(y2 - y1), sy = y1 < y2 ? 1 : -1;
      let err = dx + dy;
      let x = x1, y = y1;
      while (true) {
        api.px(x, y, 1);
        if (x === x2 && y === y2) break;
        const e2 = 2 * err;
        if (e2 >= dy) { err += dy; x += sx; }
        if (e2 <= dx) { err += dx; y += sy; }
      }
    },
    polyline(points) {
      for (let i = 1; i < points.length; i++) {
        api.line(points[i - 1][0], points[i - 1][1], points[i][0], points[i][1]);
      }
    },
    crossStar(cx, cy) {
      api.px(cx, cy);
      api.px(cx - 1, cy); api.px(cx + 1, cy);
      api.px(cx, cy - 1); api.px(cx, cy + 1);
    },
    eggOutline(cx, cy, rxTop, rxBot, ryTop, ryBot) {
      const inOuter = (dx, dy) => {
        const rx = dy <= 0 ? rxTop : rxBot;
        const ry = dy <= 0 ? ryTop : ryBot;
        return (dx * dx) / (rx * rx) + (dy * dy) / (ry * ry) <= 1.0;
      };
      const inInner = (dx, dy) => {
        const rx = dy <= 0 ? rxTop - 2 : rxBot - 2;
        const ry = dy <= 0 ? ryTop - 2 : ryBot - 2;
        if (rx < 1 || ry < 1) return false;
        return (dx * dx) / (rx * rx) + (dy * dy) / (ry * ry) <= 1.0;
      };
      for (let dy = -ryTop; dy <= ryBot; dy++) {
        for (let dx = -Math.max(rxTop, rxBot); dx <= Math.max(rxTop, rxBot); dx++) {
          if (inOuter(dx, dy) && !inInner(dx, dy)) api.px(cx + dx, cy + dy, 1);
        }
      }
    },
  };
  return api;
}

export function makeCompactBmp() { return makeBmp(32, 32); }
```

- [ ] **Step 4: Update `render` and `countOn` to use `b.w`/`b.h`**

Replace those two exports at the bottom of `src/bitmap.mjs`:

```js
export function countOn(b) { return b.buf.reduce((s, v) => s + v, 0); }

export function render(b) {
  const rows = [];
  for (let y = 0; y < b.h; y++) {
    let row = '';
    for (let x = 0; x < b.w; x++) row += b.buf[y * b.w + x] ? '#' : '.';
    rows.push(row);
  }
  return rows.join('\n');
}
```

- [ ] **Step 5: Update `encode.mjs` to use `bmp.w` as stride**

Replace `src/encode.mjs`:

```js
export function encodeXBMP(bmp, w = bmp.w, h = bmp.h) {
  return encodeRegion(bmp, 0, 0, w, h);
}

export function encodeRegion(bmp, x0, y0, w, h) {
  const bytesPerRow = w >> 3;
  const out = new Uint8Array(bytesPerRow * h);
  const stride = bmp.w;
  for (let row = 0; row < h; row++) {
    for (let col = 0; col < bytesPerRow; col++) {
      let byte = 0;
      for (let bit = 0; bit < 8; bit++) {
        const x = x0 + col * 8 + bit;
        const y = y0 + row;
        if (bmp.buf[y * stride + x]) byte |= 1 << bit;
      }
      out[row * bytesPerRow + col] = byte;
    }
  }
  return out;
}
```

- [ ] **Step 6: Run all tests**

```
cd tools/gen_visuals && npm test
```
Expected: all tests pass (previous 37 + 4 new = 41). If a snapshot test now fails because of any tiny pixel change, re-capture with `UPDATE_SNAPSHOTS=1 npm test` after manually inspecting that nothing visually broke.

- [ ] **Step 7: Commit**

```
git add tools/gen_visuals/src/bitmap.mjs tools/gen_visuals/src/encode.mjs tools/gen_visuals/test/bitmap.test.mjs tools/gen_visuals/test/encode.test.mjs
git commit -m "feat(gen): variable-size bitmap buffer + stride-aware encoder"
```

---

### Task 2: Compact 32×32 character helpers

**Files:**
- Modify: `tools/gen_visuals/src/character.mjs`
- Modify: `tools/gen_visuals/test/character.test.mjs`

- [ ] **Step 1: Add failing tests**

Append to `test/character.test.mjs`:

```js
import {
  COMPACT_W, COMPACT_H, COMPACT_FACE_CX, COMPACT_FACE_CY,
  drawCompactBody, drawCompactGoggleEyes, drawCompactBlinkEyes,
  drawCompactSadEyes, drawCompactSadBlinkEyes,
  drawCompactSmile, drawCompactFrown,
} from '../src/character.mjs';
import { makeCompactBmp, countOn } from '../src/bitmap.mjs';

test('compact constants', () => {
  assert.equal(COMPACT_W, 32);
  assert.equal(COMPACT_H, 32);
  assert.equal(COMPACT_FACE_CX, 16);
  assert.equal(COMPACT_FACE_CY, 16);
});

test('drawCompactBody fits a hollow squircle inside 32×32 with 2 px outline', () => {
  const b = makeCompactBmp();
  drawCompactBody(b);
  // Outline at the top-center edge
  assert.equal(b.buf[5 * 32 + COMPACT_FACE_CX], 1);
  // Deep interior is hollow
  assert.equal(b.buf[16 * 32 + 16], 0);
});

test('drawCompactGoggleEyes draws bridge on the forward frame', () => {
  const b = makeCompactBmp();
  drawCompactGoggleEyes(b, 0, -1, -1);
  // Bridge midpoint at face center, eye row
  assert.equal(b.buf[14 * 32 + 16], 1);
});

test('drawCompactSmile and drawCompactFrown each light up the mouth row', () => {
  for (const fn of [drawCompactSmile, drawCompactFrown]) {
    const b = makeCompactBmp();
    fn(b);
    assert.equal(b.buf[21 * 32 + 16], 1, `${fn.name} center`);
  }
});
```

- [ ] **Step 2: Run tests, verify failures**

```
cd tools/gen_visuals && npm test
```
Expected: failing — symbols don't exist yet.

- [ ] **Step 3: Append compact helpers to `src/character.mjs`**

At the bottom of `src/character.mjs`:

```js
// ===== Compact 32×32 character (used by Phase 2 mood frames) =====

export const COMPACT_W = 32;
export const COMPACT_H = 32;
export const COMPACT_BODY_W = 28;
export const COMPACT_BODY_H = 22;
export const COMPACT_BODY_R = 7;
export const COMPACT_BODY_X = (COMPACT_W - COMPACT_BODY_W) / 2;   // 2
export const COMPACT_BODY_Y = (COMPACT_H - COMPACT_BODY_H) / 2;   // 5
export const COMPACT_FACE_CX = 16;
export const COMPACT_FACE_CY = 16;

export function drawCompactBody(b) {
  b.thickRoundRect(COMPACT_BODY_X, COMPACT_BODY_Y, COMPACT_BODY_W, COMPACT_BODY_H, COMPACT_BODY_R, 2);
}

// Goggle eyes — same shape language as the 64×32 version, scaled down.
// dxEye/dyEye shifts both eyes; hlDx/hlDy positions the white highlight.
export function drawCompactGoggleEyes(b, dxEye = 0, dyEye = -1, hlDx = -1) {
  const eyeY = COMPACT_FACE_CY - 2 + dyEye;
  const eOff = 5;
  const lx = COMPACT_FACE_CX - eOff + dxEye;
  const rx = COMPACT_FACE_CX + eOff + dxEye;
  b.filledCircle(lx, eyeY, 3, 1);
  b.filledCircle(rx, eyeY, 3, 1);
  // Highlight (single white pixel)
  b.px(lx + hlDx, eyeY - 1, 0);
  b.px(rx + hlDx, eyeY - 1, 0);
  // Bridge between goggles (only on the forward / look-left frame)
  if (dyEye === -1) b.hline(lx + 3, rx - 3, eyeY, 1);
}

export function drawCompactBlinkEyes(b) {
  const eyeY = COMPACT_FACE_CY - 3;
  const eOff = 5;
  b.hline(COMPACT_FACE_CX - eOff - 2, COMPACT_FACE_CX - eOff + 2, eyeY);
  b.hline(COMPACT_FACE_CX + eOff - 2, COMPACT_FACE_CX + eOff + 2, eyeY);
  b.px(COMPACT_FACE_CX - eOff - 2, eyeY + 1);
  b.px(COMPACT_FACE_CX - eOff + 2, eyeY + 1);
  b.px(COMPACT_FACE_CX + eOff - 2, eyeY + 1);
  b.px(COMPACT_FACE_CX + eOff + 2, eyeY + 1);
}

export function drawCompactSadEyes(b, dxEye = 0) {
  const eyeY = COMPACT_FACE_CY - 1;
  const eOff = 5;
  const lx = COMPACT_FACE_CX - eOff + dxEye;
  const rx = COMPACT_FACE_CX + eOff + dxEye;
  b.filledCircle(lx, eyeY, 2, 1);
  b.filledCircle(rx, eyeY, 2, 1);
  // Drooping outer-eyelid pixels
  b.px(lx - 2, eyeY - 1, 1);
  b.px(rx + 2, eyeY - 1, 1);
}

export function drawCompactSadBlinkEyes(b) {
  const eyeY = COMPACT_FACE_CY - 1;
  const eOff = 5;
  b.px(COMPACT_FACE_CX - eOff - 2, eyeY); b.px(COMPACT_FACE_CX - eOff - 1, eyeY - 1);
  b.hline(COMPACT_FACE_CX - eOff, COMPACT_FACE_CX - eOff + 1, eyeY - 1);
  b.px(COMPACT_FACE_CX - eOff + 2, eyeY - 1); b.px(COMPACT_FACE_CX - eOff + 2, eyeY);
  b.px(COMPACT_FACE_CX + eOff - 2, eyeY); b.px(COMPACT_FACE_CX + eOff - 1, eyeY - 1);
  b.hline(COMPACT_FACE_CX + eOff, COMPACT_FACE_CX + eOff + 1, eyeY - 1);
  b.px(COMPACT_FACE_CX + eOff + 2, eyeY - 1); b.px(COMPACT_FACE_CX + eOff + 2, eyeY);
}

export function drawCompactSmile(b) {
  b.px(COMPACT_FACE_CX - 3, COMPACT_FACE_CY + 4);
  b.px(COMPACT_FACE_CX - 2, COMPACT_FACE_CY + 5);
  b.hline(COMPACT_FACE_CX - 1, COMPACT_FACE_CX + 1, COMPACT_FACE_CY + 5);
  b.px(COMPACT_FACE_CX + 2, COMPACT_FACE_CY + 5);
  b.px(COMPACT_FACE_CX + 3, COMPACT_FACE_CY + 4);
}

export function drawCompactFrown(b) {
  b.px(COMPACT_FACE_CX - 3, COMPACT_FACE_CY + 6);
  b.px(COMPACT_FACE_CX - 2, COMPACT_FACE_CY + 5);
  b.hline(COMPACT_FACE_CX - 1, COMPACT_FACE_CX + 1, COMPACT_FACE_CY + 5);
  b.px(COMPACT_FACE_CX + 2, COMPACT_FACE_CY + 5);
  b.px(COMPACT_FACE_CX + 3, COMPACT_FACE_CY + 6);
}
```

- [ ] **Step 4: Run tests**

```
cd tools/gen_visuals && npm test
```
Expected: all tests pass.

- [ ] **Step 5: Commit**

```
git add tools/gen_visuals/src/character.mjs tools/gen_visuals/test/character.test.mjs
git commit -m "feat(gen): compact 32x32 character helpers"
```

---

### Task 3: Rewrite mood frames as 3-frame 32×32 sets

**Files:**
- Rewrite: `tools/gen_visuals/src/frames/moods.mjs`
- Modify: `tools/gen_visuals/test/frames.test.mjs`
- Delete: snapshot files `test/snapshots/bored-*.txt`, `happy-3.txt`, `sad-3.txt`
- Recapture: `test/snapshots/happy-{0,1,2}.txt`, `sad-{0,1,2}.txt`

- [ ] **Step 1: Replace `src/frames/moods.mjs` entirely**

```js
import { makeCompactBmp } from '../bitmap.mjs';
import {
  drawCompactBody, drawCompactGoggleEyes, drawCompactBlinkEyes,
  drawCompactSadEyes, drawCompactSadBlinkEyes,
  drawCompactSmile, drawCompactFrown,
} from '../character.mjs';

// ====== Happy (3 frames) ======
export function happyForward() {
  const b = makeCompactBmp();
  drawCompactBody(b);
  drawCompactGoggleEyes(b, 0, -1, -1);
  drawCompactSmile(b);
  return b;
}
export function happyBlink() {
  const b = makeCompactBmp();
  drawCompactBody(b);
  drawCompactBlinkEyes(b);
  drawCompactSmile(b);
  return b;
}
export function happyLookLeft() {
  const b = makeCompactBmp();
  drawCompactBody(b);
  drawCompactGoggleEyes(b, -2, -1, +1);
  drawCompactSmile(b);
  return b;
}
export const happy = [happyForward, happyBlink, happyLookLeft];

// ====== Sad (3 frames) ======
export function sadForward() {
  const b = makeCompactBmp();
  drawCompactBody(b);
  drawCompactSadEyes(b, 0);
  drawCompactFrown(b);
  return b;
}
export function sadBlink() {
  const b = makeCompactBmp();
  drawCompactBody(b);
  drawCompactSadBlinkEyes(b);
  drawCompactFrown(b);
  return b;
}
export function sadLookLeft() {
  const b = makeCompactBmp();
  drawCompactBody(b);
  drawCompactSadEyes(b, -2);
  drawCompactFrown(b);
  return b;
}
export const sad = [sadForward, sadBlink, sadLookLeft];
```

- [ ] **Step 2: Update `test/frames.test.mjs` mood section**

Replace the existing mood test blocks (the ones referencing `bored` and 4-frame `happy/sad`) with:

```js
import { happy, sad } from '../src/frames/moods.mjs';

test('happy frames match golden snapshots (3 frames at 32×32)', () => {
  happy.forEach((make, i) => matchSnapshot(`happy-${i}`, make()));
});
test('sad frames match golden snapshots (3 frames at 32×32)', () => {
  sad.forEach((make, i) => matchSnapshot(`sad-${i}`, make()));
});
```

Remove any test that imports `bored` from `moods.mjs`.

- [ ] **Step 3: Delete stale snapshots**

```
rm tools/gen_visuals/test/snapshots/bored-*.txt
rm tools/gen_visuals/test/snapshots/happy-3.txt
rm tools/gen_visuals/test/snapshots/sad-3.txt
```

- [ ] **Step 4: Capture new mood snapshots**

```
cd tools/gen_visuals
UPDATE_SNAPSHOTS=1 npm test
```

Open each of the six new files (`happy-{0,1,2}.txt`, `sad-{0,1,2}.txt`) and visually inspect that:
- Each is 32 rows × 32 chars (smaller than the old 32×64 files).
- Body squircle is visible inside the 32×32 area.
- Happy frames have goggle eyes + smile; Sad frames have smaller drooping eyes + frown.
- Forward / Blink / Look-Left clearly differ.

If anything looks visually wrong (eyes off-center, body too big/small), report BLOCKED — geometry constants need tuning in `character.mjs`.

- [ ] **Step 5: Lock the snapshots**

```
npm test
```
Expected: all mood tests pass.

- [ ] **Step 6: Commit**

```
git add tools/gen_visuals/src/frames/moods.mjs tools/gen_visuals/test/frames.test.mjs tools/gen_visuals/test/snapshots/happy-*.txt tools/gen_visuals/test/snapshots/sad-*.txt
git add -u tools/gen_visuals/test/snapshots/  # captures the deletes
git commit -m "feat(gen): 3-frame 32x32 mood snapshots"
```

---

### Task 4: Delete hatch.mjs + its tests

**Files:**
- Delete: `tools/gen_visuals/src/frames/hatch.mjs`
- Delete: `tools/gen_visuals/test/snapshots/egg-*.txt`, `hatch-*.txt`
- Modify: `tools/gen_visuals/test/frames.test.mjs`

- [ ] **Step 1: Remove the hatch tests and import from `frames.test.mjs`**

In `test/frames.test.mjs`, delete:
- The line `import { eggBounce, hatch } from '../src/frames/hatch.mjs';`
- The test `egg bounce snapshots`
- The test `hatch frames 0-2 snapshots (frame 3 is happy[0] alias)`

- [ ] **Step 2: Delete files**

```
rm tools/gen_visuals/src/frames/hatch.mjs
rm tools/gen_visuals/test/snapshots/egg-*.txt
rm tools/gen_visuals/test/snapshots/hatch-*.txt
```

- [ ] **Step 3: Run tests**

```
cd tools/gen_visuals && npm test
```
Expected: tests pass, no missing-module errors.

- [ ] **Step 4: Commit**

```
git add -u tools/gen_visuals/src/frames tools/gen_visuals/test/frames.test.mjs tools/gen_visuals/test/snapshots
git commit -m "feat(gen): drop hatch frames + egg bounce"
```

---

### Task 5: Update emit.mjs for new bitmap formats

**Files:**
- Modify: `tools/gen_visuals/src/emit.mjs`
- Modify: `tools/gen_visuals/test/encode.test.mjs` (the `emitHeader` sanity test)

- [ ] **Step 1: Replace `src/emit.mjs`**

```js
import { encodeXBMP, encodeRegion } from './encode.mjs';
import { MINI_W, MINI_H } from './frames/mini.mjs';
import { COMPACT_W, COMPACT_H } from './character.mjs';

function hexByte(b) { return '0x' + b.toString(16).padStart(2, '0'); }

function bytesToCArrayBody(bytes) {
  const lines = [];
  for (let i = 0; i < bytes.length; i += 8) {
    lines.push('  ' + Array.from(bytes.slice(i, i + 8)).map(hexByte).join(', ') + ',');
  }
  return lines.join('\n');
}

function emitArray2D(name, frames, bytesPerFrame) {
  const lines = [];
  lines.push(`const uint8_t ${name}[${frames.length}][${bytesPerFrame}] PROGMEM = {`);
  for (let i = 0; i < frames.length; i++) {
    lines.push(`  {`);
    lines.push(bytesToCArrayBody(frames[i]));
    lines.push(`  },`);
  }
  lines.push(`};`);
  return lines.join('\n');
}

export function emitHeader({ moods, interactions, miniBitmap }) {
  const out = [];
  out.push('// AUTO-GENERATED by tools/gen_visuals — do not edit by hand.');
  out.push('// Regenerate with: cd tools/gen_visuals && npm run gen');
  out.push('#pragma once');
  out.push('#include <Arduino.h>');
  out.push('');
  out.push('// Mood frames are 32x32 (128 bytes each).  Interaction frames are 64x32 (256 bytes each).');
  out.push(`#define HAPPY_FRAME_W ${COMPACT_W}`);
  out.push(`#define HAPPY_FRAME_H ${COMPACT_H}`);
  out.push(`#define INTERACTION_FRAME_W 64`);
  out.push(`#define INTERACTION_FRAME_H 32`);
  out.push('');

  const moodBytesPerFrame = (COMPACT_W * COMPACT_H) / 8;  // 128
  out.push(emitArray2D('happy_frames', moods.happy.map((b) => encodeXBMP(b)), moodBytesPerFrame));
  out.push('');
  out.push(emitArray2D('sad_frames',   moods.sad.map((b) => encodeXBMP(b)),   moodBytesPerFrame));
  out.push('');
  out.push(emitArray2D('hack_frames',  interactions.hacking.map((b) => encodeXBMP(b)), 256));
  out.push('');
  out.push(emitArray2D('patch_frames', interactions.patching.map((b) => encodeXBMP(b)), 256));
  out.push('');
  out.push(emitArray2D('train_frames', interactions.training.map((b) => encodeXBMP(b)), 256));
  out.push('');

  const miniBytes = encodeRegion(miniBitmap, 0, 0, MINI_W, MINI_H);
  out.push(`const uint8_t mini_juppy[${miniBytes.length}] PROGMEM = {`);
  out.push(bytesToCArrayBody(miniBytes));
  out.push('};');
  out.push('');
  out.push(`#define MINI_JUPPY_W ${MINI_W}`);
  out.push(`#define MINI_JUPPY_H ${MINI_H}`);
  out.push('');
  return out.join('\n');
}
```

- [ ] **Step 2: Update `test/encode.test.mjs` emitter sanity test**

Replace the `emitHeader produces a string containing all expected symbol names` test:

```js
test('emitHeader produces a string containing all expected symbol names', () => {
  const text = emitHeader({
    moods: { happy: happy.map((f) => f()), sad: sad.map((f) => f()) },
    interactions: {
      hacking: hacking.map((f) => f()),
      patching: patching.map((f) => f()),
      training: training.map((f) => f()),
    },
    miniBitmap: miniJuppy(),
  });
  for (const sym of [
    'happy_frames', 'sad_frames',
    'hack_frames', 'patch_frames', 'train_frames',
    'mini_juppy',
    'HAPPY_FRAME_W', 'HAPPY_FRAME_H',
  ]) {
    assert.ok(text.includes(sym), `missing symbol ${sym}`);
  }
  // Sanity-check the symbols we deleted are NOT present
  for (const removed of ['bored_frames', 'hatch_frames', 'egg_bounce', 'hatch_sequence_frame']) {
    assert.ok(!text.includes(removed), `unexpected symbol ${removed}`);
  }
});
```

Update the imports at the top of `test/encode.test.mjs`:

```js
import { emitHeader } from '../src/emit.mjs';
import { happy, sad } from '../src/frames/moods.mjs';
import { hacking, patching, training } from '../src/frames/interactions.mjs';
import { miniJuppy } from '../src/frames/mini.mjs';
```

(remove `import ... from '../src/frames/hatch.mjs'` if present)

- [ ] **Step 3: Run tests**

```
cd tools/gen_visuals && npm test
```
Expected: all pass.

- [ ] **Step 4: Commit**

```
git add tools/gen_visuals/src/emit.mjs tools/gen_visuals/test/encode.test.mjs
git commit -m "feat(gen): emit 32x32 moods + drop hatch from header"
```

---

### Task 6: Update gen CLI + regenerate jupi_visuals.h

**Files:**
- Modify: `tools/gen_visuals/bin/gen.mjs`
- Create: `builds/Jupigotchi/jupi_visuals.h` (output of the regen)

- [ ] **Step 1: Replace `bin/gen.mjs`**

```js
#!/usr/bin/env node
import { writeFileSync, mkdirSync } from 'node:fs';
import { dirname, join } from 'node:path';
import { fileURLToPath } from 'node:url';

import { happy, sad } from '../src/frames/moods.mjs';
import { hacking, patching, training } from '../src/frames/interactions.mjs';
import { miniJuppy } from '../src/frames/mini.mjs';
import { emitHeader } from '../src/emit.mjs';

const REPO_ROOT = join(dirname(fileURLToPath(import.meta.url)), '..', '..', '..');
const OUT = join(REPO_ROOT, 'builds', 'Jupigotchi', 'jupi_visuals.h');

const text = emitHeader({
  moods: {
    happy: happy.map((f) => f()),
    sad:   sad.map((f) => f()),
  },
  interactions: {
    hacking:  hacking.map((f) => f()),
    patching: patching.map((f) => f()),
    training: training.map((f) => f()),
  },
  miniBitmap: miniJuppy(),
});

mkdirSync(dirname(OUT), { recursive: true });
writeFileSync(OUT, text);
console.log(`Wrote ${OUT} (${text.length} bytes of source).`);
```

- [ ] **Step 2: Run the generator**

```
cd tools/gen_visuals && npm run gen
```
Expected: `Wrote /Users/tj/Projects/Jupigotchi/builds/Jupigotchi/jupi_visuals.h (… bytes of source).`

- [ ] **Step 3: Spot-check the output**

Open `builds/Jupigotchi/jupi_visuals.h`. Confirm:
- `happy_frames[3][128]` is present
- `sad_frames[3][128]` is present
- `hack_frames[3][256]`, `patch_frames[3][256]`, `train_frames[3][256]` are present
- `mini_juppy[24]` is present
- `#define HAPPY_FRAME_W 32` and `HAPPY_FRAME_H 32` are present
- NO `bored_frames`, `hatch_frames`, `egg_bounce`, or `hatch_sequence_frame` in the file

- [ ] **Step 4: Commit**

```
git add tools/gen_visuals/bin/gen.mjs builds/Jupigotchi/jupi_visuals.h
git commit -m "feat(gen): regenerate jupi_visuals.h for Phase 2 (32x32 moods)"
```

---

### Task 7: Firmware bootstrap — copy reusable headers

**Files:**
- Copy: `builds/Jupigotchi_Test/jupi_pins.h` → `builds/Jupigotchi/jupi_pins.h`
- Copy: same for `jupi_display.h`, `jupi_leds.h`, `jupi_buttons.h`, `jupi_anim.h`

(`jupi_eeprom.h` is copied + extended in Task 9; `jupi_visuals.h` already in place from Task 6.)

- [ ] **Step 1: Copy the headers**

```
cd builds/Jupigotchi
cp ../Jupigotchi_Test/jupi_pins.h     .
cp ../Jupigotchi_Test/jupi_display.h  .
cp ../Jupigotchi_Test/jupi_leds.h     .
cp ../Jupigotchi_Test/jupi_buttons.h  .
cp ../Jupigotchi_Test/jupi_anim.h     .
ls -la
```
Expected: six `jupi_*.h` files present (the five copied + `jupi_visuals.h` from Task 6).

- [ ] **Step 2: Commit**

```
git add builds/Jupigotchi/jupi_pins.h builds/Jupigotchi/jupi_display.h builds/Jupigotchi/jupi_leds.h builds/Jupigotchi/jupi_buttons.h builds/Jupigotchi/jupi_anim.h
git commit -m "feat(fw): bootstrap Jupigotchi/ with reusable Phase 1 headers"
```

---

### Task 8: jupi_state.h — GameState, decay, mood selector

**Files:**
- Create: `builds/Jupigotchi/jupi_state.h`

- [ ] **Step 1: Write the file**

```c
#pragma once
#include <Arduino.h>

namespace jupi {

enum MoodId : uint8_t { MOOD_HAPPY = 0, MOOD_SAD = 1 };

struct GameState {
  uint8_t  happiness;     // 1..20
  uint8_t  training;      // 0..20
  uint8_t  experience;    // 0..20
  uint32_t lastDecayMs;   // RAM only, resets on power cycle
};

static GameState g_state;

constexpr uint32_t DECAY_INTERVAL_MS = 600000UL;  // 10 minutes

inline bool state_locked_happy() { return g_state.experience >= 20; }

inline MoodId state_current_mood() {
  if (state_locked_happy()) return MOOD_HAPPY;
  return (g_state.happiness >= 5) ? MOOD_HAPPY : MOOD_SAD;
}

// Clamp helpers — used by interaction handlers.
inline void state_add_happiness(uint8_t n) {
  uint16_t v = (uint16_t)g_state.happiness + n;
  g_state.happiness = (v > 20) ? 20 : (uint8_t)v;
}
inline void state_add_training(uint8_t n) {
  uint16_t v = (uint16_t)g_state.training + n;
  g_state.training = (v > 20) ? 20 : (uint8_t)v;
}
inline void state_sub_training(uint8_t n) {
  g_state.training = (g_state.training > n) ? (g_state.training - n) : 0;
}
inline void state_add_experience(uint8_t n) {
  uint16_t v = (uint16_t)g_state.experience + n;
  g_state.experience = (v > 20) ? 20 : (uint8_t)v;
}

// Called every loop iteration; decays at most 1 step per DECAY_INTERVAL_MS.
// Caller checks state to know whether we're in SLEEP (which pauses decay).
inline void state_tick_decay(uint32_t nowMs, bool paused) {
  if (state_locked_happy()) return;
  if (paused) return;
  if (g_state.happiness <= 1) return;
  if (nowMs - g_state.lastDecayMs < DECAY_INTERVAL_MS) return;
  g_state.happiness--;
  g_state.lastDecayMs = nowMs;
}

inline void state_reset_initial() {
  g_state.happiness = 20;
  g_state.training = 0;
  g_state.experience = 0;
  g_state.lastDecayMs = millis();
}

} // namespace jupi
```

- [ ] **Step 2: Commit**

```
git add builds/Jupigotchi/jupi_state.h
git commit -m "feat(fw): game state model + decay + mood selector"
```

---

### Task 9: Extend jupi_eeprom.h with state_save / state_load

**Files:**
- Copy + extend: `builds/Jupigotchi/jupi_eeprom.h`

- [ ] **Step 1: Copy Phase 1 version + replace with extended version**

```
cp builds/Jupigotchi_Test/jupi_eeprom.h builds/Jupigotchi/jupi_eeprom.h
```

Then replace the contents of `builds/Jupigotchi/jupi_eeprom.h` with:

```c
#pragma once
#include <Arduino.h>
#include <EEPROM.h>
#include "jupi_state.h"

namespace jupi {

// EEPROM layout (Phase 2):
//   Byte 0: magic (0xA5 = initialized, 0xFF = first boot)
//   Byte 1: happiness
//   Byte 2: training
//   Byte 3: experience
//   Bytes 4..255: reserved, untouched.

constexpr uint8_t EE_OFFSET_MAGIC = 0;
constexpr uint8_t EE_OFFSET_HAPP  = 1;
constexpr uint8_t EE_OFFSET_TRNG  = 2;
constexpr uint8_t EE_OFFSET_EXPR  = 3;
constexpr uint8_t EE_MAGIC        = 0xA5;

inline void state_save() {
  EEPROM.update(EE_OFFSET_MAGIC, EE_MAGIC);
  EEPROM.update(EE_OFFSET_HAPP,  g_state.happiness);
  EEPROM.update(EE_OFFSET_TRNG,  g_state.training);
  EEPROM.update(EE_OFFSET_EXPR,  g_state.experience);
}

// Returns true if a previously-saved state was loaded; false on first boot.
inline bool state_load() {
  uint8_t magic = EEPROM.read(EE_OFFSET_MAGIC);
  if (magic != EE_MAGIC) return false;
  g_state.happiness  = EEPROM.read(EE_OFFSET_HAPP);
  g_state.training   = EEPROM.read(EE_OFFSET_TRNG);
  g_state.experience = EEPROM.read(EE_OFFSET_EXPR);
  // Defensive clamps in case EEPROM is corrupt
  if (g_state.happiness  < 1 || g_state.happiness  > 20) g_state.happiness  = 20;
  if (g_state.training   > 20) g_state.training   = 0;
  if (g_state.experience > 20) g_state.experience = 0;
  return true;
}

} // namespace jupi
```

- [ ] **Step 2: Commit**

```
git add builds/Jupigotchi/jupi_eeprom.h
git commit -m "feat(fw): EEPROM save/load for game state"
```

---

### Task 10: jupi_text.h — formatters + 3×5 micro font

**Files:**
- Create: `builds/Jupigotchi/jupi_text.h`

- [ ] **Step 1: Write the file**

```c
#pragma once
#include <Arduino.h>
#include <stdlib.h>
#include <string.h>
#include "jupi_display.h"

namespace jupi {

// ---- Number formatters (replace snprintf to save ~1.5 KB of flash) ----
inline char* fmt_u16(char* dst, uint16_t v) {
  utoa(v, dst, 10);
  while (*dst) dst++;
  return dst;
}
inline char* fmt_hex8(char* dst, uint8_t v) {
  static const char H[] = "0123456789ABCDEF";
  *dst++ = H[(v >> 4) & 0xF];
  *dst++ = H[v & 0xF];
  *dst = 0;
  return dst;
}

// ---- 3×5 micro font for status-screen bar labels (M O D T R N G E X P) ----
// Glyph bits: top of each byte = leftmost column. We only need 5 bits of width per row
// but for code simplicity each row is 1 byte; bits 7..5 are the 3 pixels (b7 = left).
// Stored as 5 rows per glyph, top-to-bottom.

struct TinyGlyph { uint8_t rows[5]; };

// Maps ASCII -> TinyGlyph index, only the 10 needed chars.
static const TinyGlyph TINY_FONT[] = {
  // 'M'
  {{0b10100000, 0b11100000, 0b11100000, 0b10100000, 0b10100000}},
  // 'O'
  {{0b01000000, 0b10100000, 0b10100000, 0b10100000, 0b01000000}},
  // 'D'
  {{0b11000000, 0b10100000, 0b10100000, 0b10100000, 0b11000000}},
  // 'T'
  {{0b11100000, 0b01000000, 0b01000000, 0b01000000, 0b01000000}},
  // 'R'
  {{0b11000000, 0b10100000, 0b11000000, 0b10100000, 0b10100000}},
  // 'N'
  {{0b10100000, 0b11100000, 0b11100000, 0b11100000, 0b10100000}},
  // 'G'
  {{0b01100000, 0b10000000, 0b10100000, 0b10100000, 0b01100000}},
  // 'E'
  {{0b11100000, 0b10000000, 0b11000000, 0b10000000, 0b11100000}},
  // 'X'
  {{0b10100000, 0b10100000, 0b01000000, 0b10100000, 0b10100000}},
  // 'P'
  {{0b11000000, 0b10100000, 0b11000000, 0b10000000, 0b10000000}},
};

inline int8_t tiny_index(char c) {
  switch (c) {
    case 'M': return 0; case 'O': return 1; case 'D': return 2;
    case 'T': return 3; case 'R': return 4; case 'N': return 5;
    case 'G': return 6; case 'E': return 7; case 'X': return 8;
    case 'P': return 9;
    default: return -1;
  }
}

// Draws one 3×5 glyph at (x, y). Pixels are written via u8g2.drawPixel.
inline void draw_tiny_glyph(uint8_t x, uint8_t y, char c) {
  int8_t idx = tiny_index(c);
  if (idx < 0) return;
  const TinyGlyph& g = TINY_FONT[idx];
  for (uint8_t row = 0; row < 5; row++) {
    uint8_t bits = g.rows[row];
    if (bits & 0b10000000) u8g2.drawPixel(x,     y + row);
    if (bits & 0b01000000) u8g2.drawPixel(x + 1, y + row);
    if (bits & 0b00100000) u8g2.drawPixel(x + 2, y + row);
  }
}

// Draws a null-terminated string of tiny glyphs with 1-px kerning.
inline void draw_tiny_text(uint8_t x, uint8_t y, const char* s) {
  while (*s) {
    if (*s == ' ') {
      x += 4;
    } else {
      draw_tiny_glyph(x, y, *s);
      x += 4;
    }
    s++;
  }
}

} // namespace jupi
```

- [ ] **Step 2: Commit**

```
git add builds/Jupigotchi/jupi_text.h
git commit -m "feat(fw): formatters + 3x5 micro font for bar labels"
```

---

### Task 11: Main Jupigotchi.ino — AppState enum + setup + skeleton dispatcher

**Files:**
- Create: `builds/Jupigotchi/Jupigotchi.ino`
- Produce: `builds/Jupigotchi/Jupigotchi_t11.zip`

- [ ] **Step 1: Write the .ino**

```c
#include <Arduino.h>
#include "jupi_pins.h"
#include "jupi_display.h"
#include "jupi_leds.h"
#include "jupi_buttons.h"
#include "jupi_anim.h"
#include "jupi_state.h"
#include "jupi_eeprom.h"
#include "jupi_text.h"
#include "jupi_visuals.h"

using namespace jupi;

enum AppState : uint8_t {
  STATE_MOOD,
  STATE_MENU,
  STATE_INTERACTION,
  STATE_NEED_TRNG,
  STATE_STATUS,
  STATE_SLEEP,
  STATE_CONFIRM_RESET,
};

static AppState g_appState = STATE_MOOD;
static uint32_t g_stateEntryMs = 0;

// Forward declarations of per-state tick functions.
static void tick_mood();
static void tick_menu();
static void tick_interaction();
static void tick_need_trng();
static void tick_status();
static void tick_sleep();
static void tick_confirm_reset();

inline void transition(AppState s) {
  g_appState = s;
  g_stateEntryMs = millis();
}

inline uint32_t state_elapsed() { return millis() - g_stateEntryMs; }

void setup() {
  display_init();
  leds_init();
  buttons_init();
  buttons_calibrate();

  if (!state_load()) {
    state_reset_initial();
    state_save();
  } else {
    g_state.lastDecayMs = millis();
  }

  transition(STATE_MOOD);
}

void loop() {
  state_tick_decay(millis(), g_appState == STATE_SLEEP);

  switch (g_appState) {
    case STATE_MOOD:           tick_mood();           break;
    case STATE_MENU:           tick_menu();           break;
    case STATE_INTERACTION:    tick_interaction();    break;
    case STATE_NEED_TRNG:      tick_need_trng();      break;
    case STATE_STATUS:         tick_status();         break;
    case STATE_SLEEP:          tick_sleep();          break;
    case STATE_CONFIRM_RESET:  tick_confirm_reset();  break;
  }
}

// ---- Stub tick implementations (replaced in Tasks 12–18) ----

static void tick_mood() {
  display_clear();
  draw_centered_text(12, "MOOD STUB");
  display_send();
  if (buttons_pressed(BTN_IDX_MODE)) transition(STATE_MENU);
}
static void tick_menu() {
  display_clear();
  draw_centered_text(12, "MENU STUB");
  display_send();
  if (state_elapsed() > 10000) transition(STATE_MOOD);
}
static void tick_interaction()   { transition(STATE_MOOD); }
static void tick_need_trng()     { transition(STATE_MENU); }
static void tick_status()        { transition(STATE_MOOD); }
static void tick_sleep()         { transition(STATE_MOOD); }
static void tick_confirm_reset() { transition(STATE_MOOD); }
```

- [ ] **Step 2: Bundle zip**

```
cd builds
zip -r Jupigotchi_t11.zip Jupigotchi
unzip -l Jupigotchi_t11.zip
cd ..
```

- [ ] **Step 3: User-verify checkpoint**

The user flashes `Jupigotchi_t11.zip` on the Arduino IDE machine and confirms:
- Sketch compiles cleanly for ATtiny1614.
- On flash, the badge shows "MOOD STUB" centered on screen.
- A MODE tap switches to "MENU STUB"; SELECT tap does nothing in MOOD; the MENU times out to MOOD after ~10 s.

If compile fails or the basic flow doesn't work, fix and rebundle before proceeding.

- [ ] **Step 4: Commit**

```
git add builds/Jupigotchi/Jupigotchi.ino builds/Jupigotchi/Jupigotchi_t11.zip
git commit -m "feat(fw): main sketch scaffold + state dispatcher"
```

---

### Task 12: tick_mood — 32×32 centered render + action-frame randomness

**Files:**
- Modify: `builds/Jupigotchi/Jupigotchi.ino`
- Produce: `builds/Jupigotchi/Jupigotchi_t12.zip`

- [ ] **Step 1: Replace `tick_mood` stub + add mood animation state**

Find the line `static void tick_mood() {` and replace from there through its closing `}` with:

```c
// Mood-frame indices match the moods.mjs frame order.
constexpr uint8_t MOOD_FRAME_FORWARD   = 0;
constexpr uint8_t MOOD_FRAME_BLINK     = 1;
constexpr uint8_t MOOD_FRAME_LOOK_LEFT = 2;

struct MoodAnim {
  uint8_t  currentFrame;
  uint32_t nextActionMs;   // when to next switch from FORWARD into an action frame
  uint32_t actionEndMs;    // when current action frame ends (0 if currently FORWARD)
};
static MoodAnim g_mood;
static MoodId   g_lastMood = MOOD_HAPPY;

static void mood_roll_next_action(uint32_t nowMs) {
  // Random 4..10 seconds in Forward before next action frame
  g_mood.nextActionMs = nowMs + 4000UL + (uint32_t)random(0, 6000);
}

static void mood_start_action(uint32_t nowMs) {
  // 70% blink, 30% look-left
  if (random(0, 10) < 7) {
    g_mood.currentFrame = MOOD_FRAME_BLINK;
    g_mood.actionEndMs  = nowMs + 250;
  } else {
    g_mood.currentFrame = MOOD_FRAME_LOOK_LEFT;
    g_mood.actionEndMs  = nowMs + 1000UL + (uint32_t)random(0, 1000);
  }
}

static void mood_reset_to_forward(uint32_t nowMs) {
  g_mood.currentFrame = MOOD_FRAME_FORWARD;
  g_mood.actionEndMs  = 0;
  mood_roll_next_action(nowMs);
}

static const uint8_t* mood_frame_ptr(MoodId m, uint8_t idx) {
  return (m == MOOD_HAPPY) ? happy_frames[idx] : sad_frames[idx];
}

static void tick_mood() {
  uint32_t now = millis();

  // If mood changed (decay crossed 5, or interaction recalculated), snap to Forward
  MoodId cur = state_current_mood();
  if (cur != g_lastMood) {
    g_lastMood = cur;
    mood_reset_to_forward(now);
  }

  // Advance the action-frame timer
  if (g_mood.currentFrame == MOOD_FRAME_FORWARD) {
    if (now >= g_mood.nextActionMs) mood_start_action(now);
  } else {
    if (now >= g_mood.actionEndMs) mood_reset_to_forward(now);
  }

  // Draw the active frame centered on the 64×32 screen.
  display_clear();
  u8g2.drawXBMP(16, 0, HAPPY_FRAME_W, HAPPY_FRAME_H,
                mood_frame_ptr(cur, g_mood.currentFrame));
  display_send();

  // Inputs
  if (buttons_pressed(BTN_IDX_MODE)) transition(STATE_MENU);
  // SELECT tap: ignored in Mood Mode.
}
```

Also add the following to `setup()`, just before the `transition(STATE_MOOD)` call:

```c
randomSeed(analogRead(PIN_BTN_MODE));  // first ADC reading on touch pad as PRNG seed
mood_reset_to_forward(millis());
g_lastMood = state_current_mood();
```

- [ ] **Step 2: Bundle zip**

```
cd builds && zip -r Jupigotchi_t12.zip Jupigotchi && cd ..
```

- [ ] **Step 3: User-verify checkpoint**

Flash and confirm:
- Boot shows Happy Forward (small Juppy centered).
- Eyes blink (briefly) every few seconds.
- Pet occasionally looks left (1–2 s).
- MODE tap still opens the (stub) menu.

- [ ] **Step 4: Commit**

```
git add builds/Jupigotchi/Jupigotchi.ino builds/Jupigotchi/Jupigotchi_t12.zip
git commit -m "feat(fw): Mood Mode rendering with action-frame randomness"
```

---

### Task 13: tick_menu — carousel + dispatch

**Files:**
- Modify: `builds/Jupigotchi/Jupigotchi.ino`
- Produce: `builds/Jupigotchi/Jupigotchi_t13.zip`

- [ ] **Step 1: Replace `tick_menu` stub**

Replace the `tick_menu()` function:

```c
constexpr uint8_t MENU_COUNT = 6;
static const char* const MENU_LABELS[MENU_COUNT] = {
  "TRAIN", "HACK", "PATCH", "STATUS", "SLEEP", "RESET"
};

static uint8_t  g_menuIdx     = 0;
static uint32_t g_menuLastInputMs = 0;
static uint8_t  g_needAmount  = 0;        // 20 or 4, used by NEED_TRNG state
static uint8_t  g_pendingInteraction = 0; // see Task 14

// Forward decls for transitions used here, defined in later tasks.
static void start_interaction(uint8_t kind);  // Task 14
static void enter_sleep();                    // Task 16

static void tick_menu() {
  uint32_t now = millis();

  // Inputs
  if (buttons_pressed(BTN_IDX_MODE)) {
    g_menuIdx = (g_menuIdx + 1) % MENU_COUNT;
    g_menuLastInputMs = now;
  }
  if (buttons_pressed(BTN_IDX_SELECT)) {
    switch (g_menuIdx) {
      case 0: start_interaction(0); return;  // TRAIN
      case 1:                                // HACK
        if (g_state.training >= 20) start_interaction(1);
        else { g_needAmount = 20; transition(STATE_NEED_TRNG); }
        return;
      case 2:                                // PATCH
        if (g_state.training >= 4) start_interaction(2);
        else { g_needAmount = 4; transition(STATE_NEED_TRNG); }
        return;
      case 3: transition(STATE_STATUS); return;
      case 4: enter_sleep();          return;
      case 5: transition(STATE_CONFIRM_RESET); return;
    }
  }

  // Idle timeout
  if (now - g_menuLastInputMs > 10000) {
    transition(STATE_MOOD);
    return;
  }

  // Render carousel: "< NAME >" centered at y=8, "N/6" centered at y=22
  const char* name = MENU_LABELS[g_menuIdx];
  char line[16];
  // Build "< NAME >" with single spaces
  char* p = line;
  *p++ = '<'; *p++ = ' ';
  strcpy(p, name);
  p += strlen(name);
  *p++ = ' '; *p++ = '>'; *p = 0;

  display_clear();
  draw_centered_text(8, line);
  char page[6];
  page[0] = '1' + g_menuIdx;
  page[1] = '/';
  page[2] = '6';
  page[3] = 0;
  draw_centered_text(22, page);
  display_send();
}
```

Also add this to `setup()` after `transition(STATE_MOOD);`:

```c
g_menuLastInputMs = millis();
```

And reset the last-input timer on every entry to STATE_MENU. The cleanest way: add to `transition()`:

```c
inline void transition(AppState s) {
  g_appState = s;
  g_stateEntryMs = millis();
  if (s == STATE_MENU) {
    g_menuIdx = 0;
    g_menuLastInputMs = millis();
  }
}
```

- [ ] **Step 2: Add minimal stubs for `start_interaction` / `enter_sleep`** so the file compiles. Add these above `tick_menu`:

```c
static void start_interaction(uint8_t kind) { (void)kind; transition(STATE_INTERACTION); }
static void enter_sleep()                   { transition(STATE_SLEEP); }
```

These are replaced in Tasks 14 and 16.

- [ ] **Step 3: Bundle + user-verify**

```
cd builds && zip -r Jupigotchi_t13.zip Jupigotchi && cd ..
```

User flashes and confirms:
- MODE in Mood opens the carousel on TRAIN.
- MODE cycles TRAIN → HACK → PATCH → STATUS → SLEEP → RESET → TRAIN.
- SELECT on TRAIN drops into MOOD (stub interaction just transitions).
- 10 s with no input returns to Mood.

- [ ] **Step 4: Commit**

```
git add builds/Jupigotchi/Jupigotchi.ino builds/Jupigotchi/Jupigotchi_t13.zip
git commit -m "feat(fw): menu carousel + dispatch"
```

---

### Task 14: tick_interaction — 3-frame loop + LED + state mutation

**Files:**
- Modify: `builds/Jupigotchi/Jupigotchi.ino`
- Produce: `builds/Jupigotchi/Jupigotchi_t14.zip`

- [ ] **Step 1: Replace stub + interaction logic**

Replace the placeholder `start_interaction` (added in Task 13) and the `tick_interaction` stub:

```c
constexpr uint8_t INTER_TRAIN = 0;
constexpr uint8_t INTER_HACK  = 1;
constexpr uint8_t INTER_PATCH = 2;

struct InterAnim {
  uint8_t  kind;          // INTER_TRAIN / HACK / PATCH
  uint8_t  cyclesLeft;    // remaining 3-frame cycles
  uint8_t  frame;         // 0..2
  uint32_t frameUntilMs;  // when the current frame ends
  uint8_t  ledStep;
  uint8_t  ledPrev;       // for hacking pattern (no-repeat)
};
static InterAnim g_inter;

static const uint8_t* inter_frame_ptr(uint8_t kind, uint8_t idx) {
  switch (kind) {
    case INTER_TRAIN: return train_frames[idx];
    case INTER_HACK:  return hack_frames[idx];
    case INTER_PATCH: return patch_frames[idx];
  }
  return train_frames[idx];
}

static uint16_t inter_frame_hold_ms(uint8_t kind) {
  return (kind == INTER_HACK) ? 250 : 400;
}

static void inter_step_leds(uint8_t kind, uint8_t step, uint8_t* prev) {
  switch (kind) {
    case INTER_TRAIN: leds_pattern_training_step(step); break;
    case INTER_PATCH: leds_pattern_patching_step(step); break;
    case INTER_HACK:  leds_pattern_hacking_step(prev); break;
  }
}

static void inter_apply_state_changes(uint8_t kind) {
  if (state_locked_happy()) return;   // visuals only when Locked Happy
  switch (kind) {
    case INTER_TRAIN:
      state_add_happiness(2);
      state_add_training(4);
      break;
    case INTER_HACK:
      g_state.happiness = 20;
      state_add_experience(2);
      state_sub_training(20);
      break;
    case INTER_PATCH:
      state_add_happiness(8);
      state_add_experience(1);
      state_sub_training(4);
      break;
  }
}

static void start_interaction(uint8_t kind) {
  g_inter.kind         = kind;
  g_inter.cyclesLeft   = 2;
  g_inter.frame        = 0;
  g_inter.frameUntilMs = millis() + inter_frame_hold_ms(kind);
  g_inter.ledStep      = 0;
  g_inter.ledPrev      = 255;
  inter_step_leds(kind, 0, &g_inter.ledPrev);
  transition(STATE_INTERACTION);
}

static void tick_interaction() {
  uint32_t now = millis();

  // Advance frame if time's up
  if (now >= g_inter.frameUntilMs) {
    g_inter.frame++;
    g_inter.ledStep++;
    if (g_inter.frame >= 3) {
      g_inter.frame = 0;
      g_inter.cyclesLeft--;
      if (g_inter.cyclesLeft == 0) {
        // Done
        leds_all_off();
        inter_apply_state_changes(g_inter.kind);
        state_save();
        transition(STATE_MOOD);
        return;
      }
    }
    g_inter.frameUntilMs = now + inter_frame_hold_ms(g_inter.kind);
    inter_step_leds(g_inter.kind, g_inter.ledStep, &g_inter.ledPrev);
  }

  // Draw current frame (64×32, no offset)
  display_clear();
  u8g2.drawXBMP(0, 0, INTERACTION_FRAME_W, INTERACTION_FRAME_H,
                inter_frame_ptr(g_inter.kind, g_inter.frame));
  display_send();
  // User inputs are intentionally ignored during interactions.
}
```

- [ ] **Step 2: Bundle + user-verify**

```
cd builds && zip -r Jupigotchi_t14.zip Jupigotchi && cd ..
```

User flashes and confirms:
- Selecting TRAIN plays the 3-frame training animation with LED L→R fill, then returns to Mood. Training counter should go up (verify next via STATUS).
- Selecting HACK fails (no training) — but stub NEED_TRNG just bounces back to menu for now (Task 15 will add the flash).
- Selecting PATCH (after a few trains to reach ≥4) plays the patching loop.

- [ ] **Step 3: Commit**

```
git add builds/Jupigotchi/Jupigotchi.ino builds/Jupigotchi/Jupigotchi_t14.zip
git commit -m "feat(fw): interaction animations + LED orchestration + state mutation"
```

---

### Task 15: tick_need_trng — "NEED N" flash card

**Files:**
- Modify: `builds/Jupigotchi/Jupigotchi.ino`
- Produce: `builds/Jupigotchi/Jupigotchi_t15.zip`

- [ ] **Step 1: Replace `tick_need_trng` stub**

```c
constexpr uint32_t NEED_TRNG_DURATION_MS = 1500;

static void tick_need_trng() {
  display_clear();
  char line[12];
  strcpy(line, "NEED ");
  fmt_u16(line + 5, g_needAmount);
  draw_centered_text(16, line);
  display_send();

  if (state_elapsed() >= NEED_TRNG_DURATION_MS) {
    // Return to menu WITHOUT resetting g_menuIdx (preserve user's position).
    // We can't use the normal transition() because it resets g_menuIdx.
    g_appState = STATE_MENU;
    g_stateEntryMs = millis();
    g_menuLastInputMs = millis();
  }
}
```

- [ ] **Step 2: Bundle + verify**

```
cd builds && zip -r Jupigotchi_t15.zip Jupigotchi && cd ..
```

User flashes and confirms: HACK with insufficient training shows "NEED 20" for ~1.5 s, then returns to the menu with HACK still highlighted.

- [ ] **Step 3: Commit**

```
git add builds/Jupigotchi/Jupigotchi.ino builds/Jupigotchi/Jupigotchi_t15.zip
git commit -m "feat(fw): NEED_TRNG flash card"
```

---

### Task 16: tick_status — v2 layout (mini-Juppy + name + 3 bars)

**Files:**
- Modify: `builds/Jupigotchi/Jupigotchi.ino`
- Produce: `builds/Jupigotchi/Jupigotchi_t16.zip`

- [ ] **Step 1: Replace `tick_status` stub**

```c
static void draw_kerned_text(uint8_t x, uint8_t y, const char* s) {
  // Use u8g2 drawStr per-char with +5 step to add 1 px kerning between 4x6 chars.
  char ch[2] = { 0, 0 };
  while (*s) {
    ch[0] = *s++;
    u8g2.drawStr(x, y, ch);
    x += 5;
  }
}

static void status_draw_bar(uint8_t x, uint8_t y, uint8_t w, uint8_t h, uint8_t value, uint8_t maxValue) {
  u8g2.drawFrame(x, y, w, h);
  if (value > maxValue) value = maxValue;
  uint8_t fill = (uint16_t)(w - 2) * value / maxValue;
  if (fill > 0) u8g2.drawBox(x + 1, y + 1, fill, h - 2);
}

static void tick_status() {
  display_clear();
  // Mini-Juppy at (0, 0)
  u8g2.drawXBMP(0, 0, MINI_JUPPY_W, MINI_JUPPY_H, mini_juppy);
  // Name "JUPPY" with 1-px kerning, at (20, 3)
  draw_kerned_text(20, 3 + 6 /* baseline */, "JUPPY");
  // Bars
  draw_tiny_text(0, 14, "MOOD");
  status_draw_bar(18, 15, 46, 2, g_state.happiness, 20);
  draw_tiny_text(0, 20, "TRNG");
  status_draw_bar(18, 21, 46, 2, g_state.training, 20);
  draw_tiny_text(0, 26, "EXPR");
  status_draw_bar(18, 27, 46, 3, g_state.experience, 20);
  display_send();

  // Inputs
  if (buttons_pressed(BTN_IDX_SELECT)) { transition(STATE_MOOD); return; }
  if (state_elapsed() > 10000) { transition(STATE_MOOD); return; }
}
```

- [ ] **Step 2: Bundle + verify**

```
cd builds && zip -r Jupigotchi_t16.zip Jupigotchi && cd ..
```

User flashes and confirms:
- STATUS in menu shows: mini-Juppy upper-left, "JUPPY" beside it, 3 bars labeled MOOD/TRNG/EXPR.
- Bars accurately reflect current state values (e.g., TRNG bar grows after training).
- SELECT returns to Mood; 10 s idle returns to Mood.

- [ ] **Step 3: Commit**

```
git add builds/Jupigotchi/Jupigotchi.ino builds/Jupigotchi/Jupigotchi_t16.zip
git commit -m "feat(fw): status screen v2 layout"
```

---

### Task 17: tick_sleep + enter_sleep — blank, pause, wake on tap

**Files:**
- Modify: `builds/Jupigotchi/Jupigotchi.ino`
- Produce: `builds/Jupigotchi/Jupigotchi_t17.zip`

- [ ] **Step 1: Replace `enter_sleep` and `tick_sleep` stubs**

```c
static void enter_sleep() {
  state_save();
  display_clear();
  display_send();
  leds_all_off();
  transition(STATE_SLEEP);
}

static void tick_sleep() {
  // Decay is paused via the loop's state_tick_decay(paused=true) call.
  // Screen stays blank — no per-tick redraw needed.
  // Any button press wakes back to Mood (tap is consumed, NOT forwarded to menu).
  if (buttons_pressed(BTN_IDX_MODE) || buttons_pressed(BTN_IDX_SELECT)) {
    transition(STATE_MOOD);
    g_state.lastDecayMs = millis();   // restart the decay countdown
  }
}
```

- [ ] **Step 2: Bundle + verify**

```
cd builds && zip -r Jupigotchi_t17.zip Jupigotchi && cd ..
```

User flashes and confirms:
- SLEEP blanks the screen.
- LEDs stay off.
- A tap on either pad wakes back to Mood.
- After wake, the menu doesn't immediately open (tap is consumed by sleep wake).

- [ ] **Step 3: Commit**

```
git add builds/Jupigotchi/Jupigotchi.ino builds/Jupigotchi/Jupigotchi_t17.zip
git commit -m "feat(fw): Sleep mode with blank screen + decay pause + tap wake"
```

---

### Task 18: tick_confirm_reset — Y/N prompt

**Files:**
- Modify: `builds/Jupigotchi/Jupigotchi.ino`
- Produce: `builds/Jupigotchi/Jupigotchi_t18.zip`

- [ ] **Step 1: Replace `tick_confirm_reset` stub**

```c
static uint8_t g_resetChoice = 0;       // 0 = NO, 1 = YES

static void tick_confirm_reset() {
  uint32_t now = millis();

  // Reset choice to NO on entry
  if (state_elapsed() < 50) g_resetChoice = 0;

  if (buttons_pressed(BTN_IDX_MODE)) {
    g_resetChoice ^= 1;
    g_stateEntryMs = now;   // reset idle timer
  }
  if (buttons_pressed(BTN_IDX_SELECT)) {
    if (g_resetChoice == 1) {
      state_reset_initial();
      state_save();
    }
    transition(STATE_MOOD);
    return;
  }
  if (state_elapsed() > 10000) { transition(STATE_MOOD); return; }

  // Render: "RESET PET?" at y=4, "NO    YES" at y=20 with > < around the active choice
  display_clear();
  draw_centered_text(8, "RESET PET?");
  // NO at left, YES at right.
  // Highlighted choice is wrapped in "> <" markers.
  if (g_resetChoice == 0) {
    u8g2.drawStr(4,  24, "> NO <");
    u8g2.drawStr(40, 24, "YES");
  } else {
    u8g2.drawStr(4,  24, "NO");
    u8g2.drawStr(32, 24, "> YES <");
  }
  display_send();
}
```

- [ ] **Step 2: Bundle + verify**

```
cd builds && zip -r Jupigotchi_t18.zip Jupigotchi && cd ..
```

User flashes and confirms:
- RESET in menu shows "RESET PET?" with NO highlighted (`> NO <`).
- MODE toggles between NO and YES.
- SELECT on NO returns to Mood with state intact.
- SELECT on YES wipes state (happiness=20, training=0, experience=0) and returns to Mood.
- 10 s idle returns to Mood without wiping.

- [ ] **Step 3: Commit**

```
git add builds/Jupigotchi/Jupigotchi.ino builds/Jupigotchi/Jupigotchi_t18.zip
git commit -m "feat(fw): Reset confirmation Y/N prompt"
```

---

### Task 19: Final acceptance pass + canonical zip

**Files:**
- Produce: `builds/Jupigotchi/Jupigotchi_t19.zip`
- Produce: `builds/Jupigotchi/Jupigotchi.zip` (canonical latest)
- Modify: `README.md`

- [ ] **Step 1: Regenerate `jupi_visuals.h` to guarantee it's fresh**

```
cd tools/gen_visuals && npm test && npm run gen && cd ../..
```
Expected: all tests pass, header written.

- [ ] **Step 2: Bundle the final zip (and the canonical "latest" alias)**

```
cd builds
zip -r Jupigotchi_t19.zip Jupigotchi
cp Jupigotchi_t19.zip Jupigotchi.zip
cd ..
ls -la builds/Jupigotchi*.zip
```

- [ ] **Step 3: Update `README.md`** — append or update the "Latest build" section:

```markdown
## Latest build
- `builds/Jupigotchi/Jupigotchi.zip` — Phase 2 gameplay sketch, generated 2026-06-06.
- `builds/Jupigotchi_Test.zip` — Phase 1 hardware test sketch (historical reference).
- `builds/Jupigotchi/Jupigotchi_t<N>.zip` — checkpoint zips per major task.
```

- [ ] **Step 4: User-verify against the acceptance criteria from the spec**

The user flashes `builds/Jupigotchi/Jupigotchi.zip` and confirms each acceptance criterion from Section "Acceptance criteria" of `docs/superpowers/specs/2026-06-06-jupigotchi-phase2-design.md`. Any failure becomes a follow-up task; otherwise Phase 2 is complete.

- [ ] **Step 5: Commit**

```
git add README.md builds/Jupigotchi/Jupigotchi_t19.zip builds/Jupigotchi/Jupigotchi.zip
# Also commit any jupi_visuals.h regeneration if it changed:
git status
git add -u builds/Jupigotchi/
git commit -m "chore: phase 2 acceptance pass"
```

---

## Self-Review Notes

Reviewed against the spec on 2026-06-06:

- **Spec coverage:** Each spec section maps to one or more tasks.
  - File structure (Section "File structure") → Tasks 7, 8, 9, 10, 11.
  - State machine (Section "State machine") → Task 11 (skeleton), Tasks 12–18 (state implementations).
  - EEPROM layout + GameState (Sections "EEPROM layout" + "GameState") → Tasks 8, 9.
  - Mood Mode (Section "Mood Mode") → Task 12.
  - Menu (Section "Menu") → Task 13.
  - Interactions (Section "Interactions") → Task 14.
  - NEED_TRNG (Section "NEED_TRNG flash") → Task 15.
  - Status (Section "Status screen") → Task 16.
  - Sleep (Section "Sleep") → Task 17.
  - Reset (Section "Reset confirm") → Task 18.
  - Bitmap generator updates (Section "Bitmap generator updates") → Tasks 1–6.
  - Acceptance criteria → Task 19.
- **Placeholder scan:** No TBD/TODO. Stub functions in Task 11 are explicitly replaced by name in Tasks 12–18.
- **Type consistency:** `AppState`, `MoodId`, `GameState`, `g_state`, `g_appState`, `g_menuIdx`, `g_inter`, `g_mood`, `g_needAmount`, `g_resetChoice` are spelled consistently across all tasks. Function signatures (`tick_*`, `transition()`, `start_interaction()`, `enter_sleep()`, `state_save()`, `state_load()`, `state_reset_initial()`, `mood_*`) match between definition and call sites.
