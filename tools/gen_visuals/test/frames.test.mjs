import { test } from 'node:test';
import { happy } from '../src/frames/moods.mjs';
import { matchSnapshot } from '../src/snapshot.mjs';

test('happy frames match golden snapshots', () => {
  happy.forEach((make, i) => matchSnapshot(`happy-${i}`, make()));
});
