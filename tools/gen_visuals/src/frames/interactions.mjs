import { makeBmp } from '../bitmap.mjs';
import { drawBody, drawBackground, drawSunglasses, smug } from '../character.mjs';

function digitZero(b, x, y) {
  b.hline(x, x + 2, y);
  b.hline(x, x + 2, y + 2);
  b.px(x, y + 1);
  b.px(x + 2, y + 1);
}
function digitOne(b, x, y) {
  b.vline(x + 1, y, y + 2);
  b.px(x, y);
  b.px(x, y + 2);
  b.px(x + 2, y + 2);
}

// Deterministic 0/1 picker based on (column seed, slot, frame).
function digitPick(col, slot, frame) {
  const h = (col * 131 + slot * 17 + frame * 53 + 7) >>> 0;
  return h & 1;
}

function digitColumn(b, colX, frame, columnSeed) {
  const slotPitch = 4;
  const scrollSpeed = 5;
  const offset = (frame * scrollSpeed + columnSeed * 11) % slotPitch;
  for (let slot = -1; slot < 9; slot++) {
    const y = slot * slotPitch + offset;
    if (y < 0 || y > 29) continue;
    if (digitPick(columnSeed, slot, frame)) digitOne(b, colX, y);
    else digitZero(b, colX, y);
  }
}

function hackingFrame(frame) {
  const b = makeBmp();
  drawBackground(b);
  digitColumn(b,  1, frame,  1);
  digitColumn(b,  8, frame,  5);
  digitColumn(b, 52, frame,  9);
  digitColumn(b, 59, frame, 13);
  drawBody(b);
  drawSunglasses(b, 'full');
  smug(b);
  return b;
}

export const hacking = [
  () => hackingFrame(0),
  () => hackingFrame(1),
  () => hackingFrame(2),
];
