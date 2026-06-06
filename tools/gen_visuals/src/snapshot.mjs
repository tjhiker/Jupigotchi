import { readFileSync, writeFileSync, existsSync } from 'node:fs';
import { dirname, join } from 'node:path';
import { fileURLToPath } from 'node:url';
import { render } from './bitmap.mjs';

const __dirname = dirname(fileURLToPath(import.meta.url));
const SNAP_DIR = join(__dirname, '..', 'test', 'snapshots');

// Compare or write a golden ASCII snapshot. If UPDATE_SNAPSHOTS=1 in the
// environment, missing/stale snapshots are written; otherwise a mismatch throws.
export function matchSnapshot(name, bmp) {
  const actual = render(bmp);
  const path = join(SNAP_DIR, `${name}.txt`);
  if (process.env.UPDATE_SNAPSHOTS === '1' || !existsSync(path)) {
    writeFileSync(path, actual);
    return;
  }
  const expected = readFileSync(path, 'utf8');
  if (expected !== actual) {
    throw new Error(`Snapshot mismatch for ${name}.\nRe-run with UPDATE_SNAPSHOTS=1 to accept.`);
  }
}
