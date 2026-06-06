import { test } from 'node:test';
import assert from 'node:assert/strict';
import { makeBmp } from '../src/bitmap.mjs';
import { encodeXBMP, encodeRegion } from '../src/encode.mjs';

test('all-zero buffer encodes to 256 zero bytes', () => {
  const out = encodeXBMP(makeBmp());
  assert.equal(out.length, 256);
  assert.ok(out.every((v) => v === 0));
});

test('single leftmost pixel sets bit 0 of byte 0', () => {
  const b = makeBmp();
  b.px(0, 0);
  const out = encodeXBMP(b);
  assert.equal(out[0], 0b00000001);
});

test('the 8th pixel on row 0 sets bit 7 of byte 0', () => {
  const b = makeBmp();
  b.px(7, 0);
  const out = encodeXBMP(b);
  assert.equal(out[0], 0b10000000);
});

test('first pixel of row 1 lands in byte 8', () => {
  const b = makeBmp();
  b.px(0, 1);
  const out = encodeXBMP(b);
  assert.equal(out[8], 0b00000001);
});

test('encodeRegion packs an arbitrary WxH window', () => {
  const b = makeBmp();
  b.rect(0, 0, 16, 12);
  const out = encodeRegion(b, 0, 0, 16, 12);
  assert.equal(out.length, 24);
  assert.ok(out.every((v) => v === 0xff));
});
