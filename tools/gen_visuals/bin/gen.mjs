#!/usr/bin/env node
import { writeFileSync, mkdirSync } from 'node:fs';
import { dirname, join } from 'node:path';
import { fileURLToPath } from 'node:url';

import { loadBmp } from '../src/bmp.mjs';
import { emitHeader } from '../src/emit.mjs';

const REPO_ROOT = join(dirname(fileURLToPath(import.meta.url)), '..', '..', '..');
const ASSETS = join(REPO_ROOT, 'assets');
const OUT = join(REPO_ROOT, 'builds', 'Jupigotchi', 'jupi_visuals.h');

const asset = (name) => loadBmp(join(ASSETS, name));

const { text, total, raw } = emitHeader({
  moods:   [asset('Mood1.bmp'), asset('Mood2.bmp'), asset('Mood3.bmp')],
  bounce:  asset('Bounce2.bmp'),
  status:  asset('Status.bmp'),
  blink:   asset('Blink.bmp'),
  interactions: {
    train: [asset('Train1.bmp'), asset('Train2.bmp'), asset('Train3.bmp')],
    hack:  [asset('Hack1.bmp'),  asset('Hack2.bmp'),  asset('Hack3.bmp')],
    patch: [asset('Patch1.bmp'), asset('Patch2.bmp'), asset('Patch3.bmp')],
  },
});

mkdirSync(dirname(OUT), { recursive: true });
writeFileSync(OUT, text);
console.log(`Wrote ${OUT}`);
console.log(`Frame storage: ${total} bytes (${raw} raw, saved ${raw - total}).`);
