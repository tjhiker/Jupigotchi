// U8g2's drawXBMP expects bytes packed LSB-first: bit 0 = leftmost pixel.
export function encodeXBMP(bmp, w = bmp.w, h = bmp.h) {
  return encodeRegion(bmp, 0, 0, w, h);
}

export function encodeRegion(bmp, x0, y0, w, h) {
  const bytesPerRow = w >> 3;
  const out = new Uint8Array(bytesPerRow * h);
  const stride = bmp.w;
  for (let row = 0; row < h; row++) {
    for (let col = 0; col < bytesPerRow; col++) {
      let byte = 0;
      for (let bit = 0; bit < 8; bit++) {
        const x = x0 + col * 8 + bit;
        const y = y0 + row;
        if (bmp.buf[y * stride + x]) byte |= 1 << bit;
      }
      out[row * bytesPerRow + col] = byte;
    }
  }
  return out;
}
