import { test } from 'node:test';
import assert from 'node:assert/strict';
import { makeBmp, makeCompactBmp } from '../src/bitmap.mjs';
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

test('encoding a compact 32×32 buffer uses stride 32', () => {
  const b = makeCompactBmp();
  b.px(0, 0);
  b.px(0, 1);
  const out = encodeXBMP(b);
  assert.equal(out.length, 32 * 32 / 8);
  assert.equal(out[0], 0b00000001);
  assert.equal(out[4], 0b00000001);
});

test('encodeRegion pads sub-byte widths up to ceil(w/8) bytes per row', () => {
  const b = makeBmp(14, 5);
  b.px(0, 0);   // leftmost
  b.px(13, 0);  // rightmost (lands in 2nd byte, bit 5)
  const out = encodeRegion(b, 0, 0, 14, 5);
  assert.equal(out.length, 2 * 5); // ceil(14/8)=2 bytes/row
  assert.equal(out[0], 0b00000001);
  assert.equal(out[1], 0b00100000);
});
