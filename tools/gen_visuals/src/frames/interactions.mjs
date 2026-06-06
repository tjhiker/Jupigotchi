import { makeBmp } from '../bitmap.mjs';
import {
  drawBody, drawBackground, drawSunglasses, smug,
  drawGoggleEyes, smile, BODY_X, BODY_Y, BODY_W, BODY_H, FACE_CX, FACE_CY,
} from '../character.mjs';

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

function orbitDots(b, startDeg) {
  const rx = 22, ry = 14, count = 6;
  for (let i = 0; i < count; i++) {
    const deg = startDeg + i * (360 / count);
    const rad = (deg * Math.PI) / 180;
    const x = Math.round(FACE_CX + rx * Math.cos(rad));
    const y = Math.round(FACE_CY + ry * Math.sin(rad));
    if (x < 0 || x >= 64 || y < 0 || y >= 32) continue;
    if (x > BODY_X + 1 && x < BODY_X + BODY_W - 2 && y > BODY_Y + 1 && y < BODY_Y + BODY_H - 2) continue;
    b.px(x, y);
  }
}

function patchingFrame(frame) {
  const b = makeBmp();
  drawBackground(b); drawBody(b);
  const looks = [[-2, 0, +1], [0, 0, -1], [+2, 0, -1]];
  const [dx, dy, hl] = looks[frame];
  drawGoggleEyes(b, dx, dy, hl, -1);
  smile(b);
  orbitDots(b, frame * 20);
  return b;
}

export const patching = [
  () => patchingFrame(0),
  () => patchingFrame(1),
  () => patchingFrame(2),
];

function bitOne(b, x, y)  { b.vline(x, y, y + 1); }
function bitZero(b, x, y) { b.rect(x, y, 2, 2, 1); b.px(x, y, 0); b.px(x + 1, y + 1, 0); }
function bitDot(b, x, y)  { b.px(x, y); }

function tr1() {
  const b = makeBmp(); drawBackground(b); drawBody(b);
  drawSunglasses(b, 'empty'); smile(b);
  bitOne(b, 4, 8); bitDot(b, 6, 12); bitDot(b, 5, 17);
  bitZero(b, 57, 8); bitDot(b, 56, 12); bitDot(b, 58, 17);
  return b;
}
function tr2() {
  const b = makeBmp(); drawBackground(b); drawBody(b);
  drawSunglasses(b, 'half'); smile(b);
  bitDot(b, 9, 9); bitOne(b, 10, 13); bitDot(b, 11, 18);
  bitDot(b, 53, 9); bitZero(b, 52, 13); bitDot(b, 52, 18);
  return b;
}
function tr3() {
  const b = makeBmp(); drawBackground(b); drawBody(b);
  drawSunglasses(b, 'full-interlaced'); smile(b);
  bitDot(b, 14, 11); bitDot(b, 13, 16);
  bitDot(b, 49, 11); bitDot(b, 50, 16);
  return b;
}

export const training = [tr1, tr2, tr3];
