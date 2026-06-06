export function makeBmp() {
  const buf = new Uint8Array(64 * 32);
  const api = {
    buf,
    px(x, y, on = 1) {
      if (x < 0 || x >= 64 || y < 0 || y >= 32) return;
      buf[y * 64 + x] = on;
    },
    rect(x, y, w, h, on = 1) {
      for (let dy = 0; dy < h; dy++)
        for (let dx = 0; dx < w; dx++)
          api.px(x + dx, y + dy, on);
    },
    hline(x1, x2, y, on = 1) { for (let x = x1; x <= x2; x++) api.px(x, y, on); },
    vline(x, y1, y2, on = 1) { for (let y = y1; y <= y2; y++) api.px(x, y, on); },
  };
  return api;
}
