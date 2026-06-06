import { test } from 'node:test';
import assert from 'node:assert/strict';
import { makeBmp, makeCompactBmp, countOn } from '../src/bitmap.mjs';
import {
  drawBody, drawBackground, drawGoggleEyes, drawBlinkEyes,
  drawBoredEyes, drawSadEyes, drawSadBlinkEyes,
  drawSunglasses, smile, flatMouth, frown, smug,
  BODY_X, BODY_Y, BODY_W, BODY_H, FACE_CX, FACE_CY,
  COMPACT_W, COMPACT_H, COMPACT_FACE_CX, COMPACT_FACE_CY,
  drawCompactBody, drawCompactGoggleEyes, drawCompactBlinkEyes,
  drawCompactSadEyes, drawCompactSadBlinkEyes,
  drawCompactSmile, drawCompactFrown,
} from '../src/character.mjs';

test('body geometry constants match the design spec', () => {
  assert.equal(BODY_W, 34);
  assert.equal(BODY_H, 24);
  assert.equal(BODY_X, 15);
  assert.equal(BODY_Y, 4);
  assert.equal(FACE_CX, 32);
  assert.equal(FACE_CY, 16);
});

test('drawBody produces a 2px hollow squircle outline', () => {
  const b = makeBmp();
  drawBody(b);
  assert.equal(b.buf[BODY_Y * 64 + FACE_CX], 1);
  assert.equal(b.buf[(BODY_Y + 6) * 64 + FACE_CX], 0);
});

test('drawBackground adds exactly 3 stars (15 pixels) outside the body', () => {
  const b = makeBmp();
  drawBackground(b);
  assert.equal(countOn(b), 15);
});

test('drawGoggleEyes places a bridge between the two eyes (default forward)', () => {
  const b = makeBmp();
  drawGoggleEyes(b);
  assert.equal(b.buf[(FACE_CY - 2) * 64 + FACE_CX], 1);
});

test('drawGoggleEyes look-up omits the bridge', () => {
  const b = makeBmp();
  drawGoggleEyes(b, 0, -1, -1, 1);
  assert.equal(b.buf[(FACE_CY - 2) * 64 + FACE_CX], 0);
});

test('drawSunglasses full-fill makes the inner lens pixels black', () => {
  const b = makeBmp();
  drawSunglasses(b, 'full');
  assert.equal(b.buf[13 * 64 + 24], 1);
});

test('drawSunglasses empty leaves the inner lens transparent', () => {
  const b = makeBmp();
  drawSunglasses(b, 'empty');
  assert.equal(b.buf[13 * 64 + 24], 0);
});

test('smile, flatMouth, frown each light up the y=FACE_CY+5 row near the center', () => {
  for (const fn of [smile, flatMouth, frown]) {
    const b = makeBmp();
    fn(b);
    assert.equal(b.buf[(FACE_CY + 5) * 64 + FACE_CX], 1, `${fn.name} center`);
  }
});

test('compact constants', () => {
  assert.equal(COMPACT_W, 32);
  assert.equal(COMPACT_H, 32);
  assert.equal(COMPACT_FACE_CX, 16);
  assert.equal(COMPACT_FACE_CY, 16);
});

test('drawCompactBody fits a hollow squircle inside 32×32 with 2 px outline', () => {
  const b = makeCompactBmp();
  drawCompactBody(b);
  assert.equal(b.buf[5 * 32 + COMPACT_FACE_CX], 1);
  assert.equal(b.buf[16 * 32 + 16], 0);
});

test('drawCompactGoggleEyes draws bridge on the forward frame', () => {
  const b = makeCompactBmp();
  drawCompactGoggleEyes(b, 0, -1, -1);
  // Bridge sits at eyeY = COMPACT_FACE_CY - 2 + dyEye = 13, spanning x=14..18.
  assert.equal(b.buf[13 * 32 + 16], 1);
});

test('drawCompactSmile and drawCompactFrown each light up the mouth row', () => {
  for (const fn of [drawCompactSmile, drawCompactFrown]) {
    const b = makeCompactBmp();
    fn(b);
    assert.equal(b.buf[21 * 32 + 16], 1, `${fn.name} center`);
  }
});
