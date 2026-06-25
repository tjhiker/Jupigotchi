import { readFileSync } from 'node:fs';

// Load a 24-bit (uncompressed) Windows BMP into the {w, h, buf} shape the
// encoder expects. Pixel convention for Jupigotchi assets: BLACK = lit (1),
// WHITE = off (0).  BMP rows are stored bottom-up, pixels as B,G,R.
export function loadBmp(path) {
  const b = readFileSync(path);
  if (b[0] !== 0x42 || b[1] !== 0x4d) throw new Error(`${path}: not a BMP`);
  const dataOffset = b.readUInt32LE(10);
  const w = b.readInt32LE(18);
  const h = b.readInt32LE(22);
  const bpp = b.readUInt16LE(28);
  if (bpp !== 24) throw new Error(`${path}: expected 24bpp, got ${bpp}`);
  const rowSize = Math.floor((bpp * w + 31) / 32) * 4; // padded to 4 bytes
  const buf = new Uint8Array(w * h);
  for (let y = 0; y < h; y++) {
    const srcRow = h - 1 - y; // bottom-up
    for (let x = 0; x < w; x++) {
      const i = dataOffset + srcRow * rowSize + x * 3;
      const blue = b[i], green = b[i + 1], red = b[i + 2];
      buf[y * w + x] = (red < 128 && green < 128 && blue < 128) ? 1 : 0;
    }
  }
  return { w, h, buf };
}
