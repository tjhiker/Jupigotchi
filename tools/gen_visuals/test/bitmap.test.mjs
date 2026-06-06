import { test } from 'node:test';
import assert from 'node:assert/strict';
import { makeBmp } from '../src/bitmap.mjs';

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
