import { test } from 'node:test';
import assert from 'node:assert/strict';
import { join, dirname } from 'node:path';
import { fileURLToPath } from 'node:url';
import { loadBmp } from '../src/bmp.mjs';
import { encodeXBMP } from '../src/encode.mjs';
import { emitHeader } from '../src/emit.mjs';

const ASSETS = join(dirname(fileURLToPath(import.meta.url)), '..', '..', '..', 'assets');
const asset = (n) => loadBmp(join(ASSETS, n));

test('mood/interaction/status assets load as 64x32', () => {
  for (const n of ['Mood1.bmp', 'Mood2.bmp', 'Mood3.bmp', 'Bounce2.bmp',
                   'Status.bmp', 'Train1.bmp', 'Hack1.bmp', 'Patch1.bmp']) {
    const b = asset(n);
    assert.equal(b.w, 64, `${n} width`);
    assert.equal(b.h, 32, `${n} height`);
    assert.equal(encodeXBMP(b).length, 256, `${n} encodes to 256 bytes`);
  }
});

test('blink asset loads as 14x5 and BLACK maps to lit', () => {
  const b = asset('Blink.bmp');
  assert.equal(b.w, 14);
  assert.equal(b.h, 5);
  // Row 1 of the blink art has lit pixels at cols 3 and 10 (the eye tops).
  assert.equal(b.buf[1 * 14 + 3], 1);
  assert.equal(b.buf[1 * 14 + 10], 1);
  assert.equal(b.buf[0 * 14 + 0], 0); // top-left is blank
});

test('emitHeader emits all expected symbols and a flag byte per frame', () => {
  const { text } = emitHeader({
    moods: [asset('Mood1.bmp'), asset('Mood2.bmp'), asset('Mood3.bmp')],
    bounce: asset('Bounce2.bmp'),
    status: asset('Status.bmp'),
    blink: asset('Blink.bmp'),
    interactions: {
      train: [asset('Train1.bmp'), asset('Train2.bmp'), asset('Train3.bmp')],
      hack: [asset('Hack1.bmp'), asset('Hack2.bmp'), asset('Hack3.bmp')],
      patch: [asset('Patch1.bmp'), asset('Patch2.bmp'), asset('Patch3.bmp')],
    },
  });
  for (const sym of ['mood_frames', 'bounce_frame', 'status_card',
                     'train_frames', 'hack_frames', 'patch_frames',
                     'blink_bits', 'BLINK_X', 'FRAME_BYTES']) {
    assert.ok(text.includes(sym), `missing symbol ${sym}`);
  }
  for (const removed of ['mini_juppy', 'happy_frames', 'sad_frames']) {
    assert.ok(!text.includes(removed), `unexpected stale symbol ${removed}`);
  }
});
