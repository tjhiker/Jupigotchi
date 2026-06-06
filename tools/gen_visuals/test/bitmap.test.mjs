import { test } from 'node:test';
import assert from 'node:assert/strict';
import { makeBmp, makeCompactBmp } from '../src/bitmap.mjs';
import { countOn, render } from '../src/bitmap.mjs';

test('makeBmp returns a 64*32 zero-initialized buffer', () => {
  const b = makeBmp();
  assert.equal(b.buf.length, 64 * 32);
  assert.ok(b.buf.every((v) => v === 0));
});

test('px sets a single pixel and is bounds-checked', () => {
  const b = makeBmp();
  b.px(3, 4);
  assert.equal(b.buf[4 * 64 + 3], 1);
  b.px(-1, 0);
  b.px(64, 0);
  b.px(0, -1);
  b.px(0, 32);
  assert.equal(b.buf.reduce((s, v) => s + v, 0), 1);
});

test('px with on=0 clears a pixel', () => {
  const b = makeBmp();
  b.px(5, 5, 1);
  b.px(5, 5, 0);
  assert.equal(b.buf[5 * 64 + 5], 0);
});

test('rect fills a rectangular region', () => {
  const b = makeBmp();
  b.rect(2, 3, 4, 2);
  for (let y = 3; y <= 4; y++)
    for (let x = 2; x <= 5; x++)
      assert.equal(b.buf[y * 64 + x], 1, `(${x},${y}) should be on`);
  assert.equal(b.buf[3 * 64 + 1], 0);
});

test('hline draws a horizontal segment inclusive on both ends', () => {
  const b = makeBmp();
  b.hline(2, 5, 7);
  for (let x = 2; x <= 5; x++) assert.equal(b.buf[7 * 64 + x], 1);
  assert.equal(b.buf[7 * 64 + 1], 0);
  assert.equal(b.buf[7 * 64 + 6], 0);
});

test('vline draws a vertical segment inclusive on both ends', () => {
  const b = makeBmp();
  b.vline(8, 3, 6);
  for (let y = 3; y <= 6; y++) assert.equal(b.buf[y * 64 + 8], 1);
});

test('filledCircle includes pixels within radius and excludes outside', () => {
  const b = makeBmp();
  b.filledCircle(10, 10, 3);
  // center is on
  assert.equal(b.buf[10 * 64 + 10], 1);
  // exactly r=3 pixels in the cardinal directions are on
  assert.equal(b.buf[10 * 64 + 13], 1);
  assert.equal(b.buf[10 * 64 + 7], 1);
  assert.equal(b.buf[13 * 64 + 10], 1);
  assert.equal(b.buf[7 * 64 + 10], 1);
  // (3,3) corner is outside the disc (distance > 3)
  assert.equal(b.buf[(10 + 3) * 64 + (10 + 3)], 0);
});

test('filledRoundRect with r=0 behaves like rect', () => {
  const b = makeBmp();
  b.filledRoundRect(2, 2, 4, 3, 0);
  assert.equal(countOn(b), 4 * 3);
});

test('filledRoundRect corners are absent for large r', () => {
  const b = makeBmp();
  b.filledRoundRect(0, 0, 8, 8, 3);
  // corner pixel (0,0) is outside the rounded shape
  assert.equal(b.buf[0], 0);
  // center pixel is on
  assert.equal(b.buf[4 * 64 + 4], 1);
});

test('thickRoundRect produces a 2px ring by default', () => {
  const b = makeBmp();
  b.thickRoundRect(10, 10, 10, 10, 3, 2);
  // outer ring pixel on (top flat edge at dx=3, dy=0)
  assert.equal(b.buf[10 * 64 + 13], 1);
  // 2 px in from the edge should be cleared (interior of ring)
  assert.equal(b.buf[14 * 64 + 14], 0);
});

test('line draws bresenham diagonal', () => {
  const b = makeBmp();
  b.line(0, 0, 3, 3);
  for (let i = 0; i <= 3; i++) assert.equal(b.buf[i * 64 + i], 1);
});

test('polyline draws connected segments', () => {
  const b = makeBmp();
  b.polyline([[0, 0], [3, 0], [3, 3]]);
  assert.equal(b.buf[0], 1);
  assert.equal(b.buf[3], 1);
  assert.equal(b.buf[3 * 64 + 3], 1);
});

test('crossStar draws a 5-pixel plus sign', () => {
  const b = makeBmp();
  b.crossStar(10, 10);
  assert.equal(b.buf[10 * 64 + 10], 1);   // center
  assert.equal(b.buf[10 * 64 + 9], 1);
  assert.equal(b.buf[10 * 64 + 11], 1);
  assert.equal(b.buf[9 * 64 + 10], 1);
  assert.equal(b.buf[11 * 64 + 10], 1);
  assert.equal(countOn(b), 5);
});

test('eggOutline draws a hollow asymmetric ellipse', () => {
  const b = makeBmp();
  b.eggOutline(32, 16, 12, 11, 14, 13); // rxTop, rxBot, ryTop, ryBot
  // points on the perimeter are on
  assert.equal(b.buf[(16 - 14) * 64 + 32], 1); // topmost
  assert.equal(b.buf[(16 + 13) * 64 + 32], 1); // bottommost
  // center is hollow
  assert.equal(b.buf[16 * 64 + 32], 0);
});

test('makeCompactBmp returns a 32*32 zero-initialized buffer', () => {
  const b = makeCompactBmp();
  assert.equal(b.buf.length, 32 * 32);
  assert.equal(b.w, 32);
  assert.equal(b.h, 32);
  assert.ok(b.buf.every((v) => v === 0));
});

test('compact bmp px is bounds-checked at 32×32', () => {
  const b = makeCompactBmp();
  b.px(31, 31);
  b.px(32, 31);
  b.px(31, 32);
  assert.equal(b.buf.reduce((s, v) => s + v, 0), 1);
});

test('makeBmp default args still produce a 64×32 buffer', () => {
  const b = makeBmp();
  assert.equal(b.buf.length, 64 * 32);
  assert.equal(b.w, 64);
  assert.equal(b.h, 32);
});
