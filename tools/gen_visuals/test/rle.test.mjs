import { test } from 'node:test';
import assert from 'node:assert/strict';
import { packbits, unpackbits, encodeFrame } from '../src/rle.mjs';

function roundtrip(arr) {
  const d = Uint8Array.from(arr);
  const packed = packbits(d);
  const back = unpackbits(packed, d.length);
  assert.deepEqual(Array.from(back), arr, `roundtrip failed for ${arr}`);
  return packed;
}

test('packbits roundtrips an all-zero buffer and compresses it hard', () => {
  const packed = roundtrip(new Array(256).fill(0));
  assert.ok(packed.length <= 6, `256 zeros should pack tiny, got ${packed.length}`);
});

test('packbits roundtrips alternating bytes (incompressible-ish)', () => {
  const arr = [];
  for (let i = 0; i < 64; i++) arr.push(i % 2 ? 0xaa : 0x55);
  roundtrip(arr);
});

test('packbits roundtrips a mix of runs and literals', () => {
  roundtrip([1, 1, 1, 2, 3, 4, 5, 5, 9, 0, 0, 0, 0, 7]);
});

test('packbits roundtrips random data without corruption', () => {
  const arr = [];
  let s = 12345;
  for (let i = 0; i < 300; i++) { s = (s * 1103515245 + 12345) & 0x7fffffff; arr.push(s & 0xff); }
  roundtrip(arr);
});

test('encodeFrame prefixes flag 1 when compression helps', () => {
  const raw = Uint8Array.from(new Array(256).fill(0));
  const { flag, bytes } = encodeFrame(raw);
  assert.equal(flag, 1);
  assert.equal(bytes[0], 1);
  assert.deepEqual(Array.from(unpackbits(bytes.slice(1), 256)), Array.from(raw));
});

test('encodeFrame falls back to raw (flag 0) when packing would expand', () => {
  // High-entropy: alternating unique-ish bytes defeat RLE.
  const raw = Uint8Array.from(Array.from({ length: 256 }, (_, i) => (i * 7 + (i % 3)) & 0xff));
  const { flag, bytes } = encodeFrame(raw);
  assert.equal(flag, 0);
  assert.equal(bytes.length, 257);
  assert.deepEqual(Array.from(bytes.slice(1)), Array.from(raw));
});
