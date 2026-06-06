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

import { emitHeader } from '../src/emit.mjs';
import { happy, bored, sad } from '../src/frames/moods.mjs';
import { hacking, patching, training } from '../src/frames/interactions.mjs';
import { eggBounce, hatch } from '../src/frames/hatch.mjs';
import { miniJuppy } from '../src/frames/mini.mjs';

test('emitHeader produces a string containing all expected symbol names', () => {
  const text = emitHeader({
    moods: { happy: happy.map((f) => f()), bored: bored.map((f) => f()), sad: sad.map((f) => f()) },
    interactions: {
      hacking: hacking.map((f) => f()),
      patching: patching.map((f) => f()),
      training: training.map((f) => f()),
    },
    hatchFrames: hatch.slice(0, 3).map((f) => f()),
    eggBounceFrames: eggBounce.map((f) => f()),
    miniBitmap: miniJuppy(),
  });
  for (const sym of [
    'happy_frames', 'bored_frames', 'sad_frames',
    'hack_frames', 'patch_frames', 'train_frames',
    'hatch_frames', 'egg_bounce', 'mini_juppy',
    'hatch_sequence_frame',
  ]) {
    assert.ok(text.includes(sym), `missing symbol ${sym}`);
  }
});
