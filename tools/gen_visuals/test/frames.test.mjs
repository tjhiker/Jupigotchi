import { test } from 'node:test';
import { happy, bored, sad } from '../src/frames/moods.mjs';
import { hacking, patching, training } from '../src/frames/interactions.mjs';
import { eggBounce, hatch } from '../src/frames/hatch.mjs';
import { miniJuppy } from '../src/frames/mini.mjs';
import { matchSnapshot } from '../src/snapshot.mjs';

test('happy frames match golden snapshots', () => {
  happy.forEach((make, i) => matchSnapshot(`happy-${i}`, make()));
});
test('bored frames match golden snapshots', () => {
  bored.forEach((make, i) => matchSnapshot(`bored-${i}`, make()));
});
test('sad frames match golden snapshots', () => {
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
test('egg bounce snapshots', () => {
  eggBounce.forEach((m, i) => matchSnapshot(`egg-${i}`, m()));
});
test('hatch frames 0-2 snapshots (frame 3 is happy[0] alias)', () => {
  for (let i = 0; i < 3; i++) matchSnapshot(`hatch-${i}`, hatch[i]());
});
test('mini juppy snapshot', () => matchSnapshot('mini', miniJuppy()));
