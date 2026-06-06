#!/usr/bin/env node
import { writeFileSync, mkdirSync } from 'node:fs';
import { dirname, join } from 'node:path';
import { fileURLToPath } from 'node:url';

import { happy, bored, sad } from '../src/frames/moods.mjs';
import { hacking, patching, training } from '../src/frames/interactions.mjs';
import { eggBounce, hatch } from '../src/frames/hatch.mjs';
import { miniJuppy } from '../src/frames/mini.mjs';
import { emitHeader } from '../src/emit.mjs';

const REPO_ROOT = join(dirname(fileURLToPath(import.meta.url)), '..', '..', '..');
const OUT = join(REPO_ROOT, 'builds', 'Jupigotchi_Test', 'jupi_visuals.h');

const text = emitHeader({
  moods: {
    happy: happy.map((f) => f()),
    bored: bored.map((f) => f()),
    sad:   sad.map((f) => f()),
  },
  interactions: {
    hacking:  hacking.map((f) => f()),
    patching: patching.map((f) => f()),
    training: training.map((f) => f()),
  },
  hatchFrames: hatch.slice(0, 3).map((f) => f()),
  eggBounceFrames: eggBounce.map((f) => f()),
  miniBitmap: miniJuppy(),
});

mkdirSync(dirname(OUT), { recursive: true });
writeFileSync(OUT, text);
console.log(`Wrote ${OUT} (${text.length} bytes of source).`);
