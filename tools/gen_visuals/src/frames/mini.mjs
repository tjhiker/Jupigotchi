import { makeBmp } from '../bitmap.mjs';

// A small standalone bitmap (16 wide × 12 tall) packed into the upper-left of
// the standard 64×32 buffer. The emitter slices and packs only the 16×12 area.
export function miniJuppy() {
  const b = makeBmp();
  b.thickRoundRect(0, 1, 16, 11, 3, 1);
  b.rect(4, 5, 2, 2);
  b.rect(10, 5, 2, 2);
  b.px(7, 9); b.px(8, 9);
  return b;
}

export const MINI_W = 16;
export const MINI_H = 12;
