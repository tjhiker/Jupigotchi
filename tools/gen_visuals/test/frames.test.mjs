import { test } from 'node:test';
import { happy, sad } from '../src/frames/moods.mjs';
import { hacking, patching, training } from '../src/frames/interactions.mjs';
import { miniJuppy } from '../src/frames/mini.mjs';
import { matchSnapshot } from '../src/snapshot.mjs';

test('happy frames match golden snapshots (3 frames at 32×32)', () => {
  happy.forEach((make, i) => matchSnapshot(`happy-${i}`, make()));
});
test('sad frames match golden snapshots (3 frames at 32×32)', () => {
  sad.forEach((make, i) => matchSnapshot(`sad-${i}`, make()));
});
test('hacking frames match golden snapshots', () => {
  hacking.forEach((make, i) => matchSnapshot(`hacking-${i}`, make()));
});
test('patching frames match golden snapshots', () => {
  patching.forEach((make, i) => matchSnapshot(`patching-${i}`, make()));
});
test('training frames match golden snapshots', () => {
  training.forEach((make, i) => matchSnapshot(`training-${i}`, make()));
});
test('mini juppy snapshot', () => matchSnapshot('mini', miniJuppy()));
