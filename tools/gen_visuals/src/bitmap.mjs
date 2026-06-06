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
    filledCircle(cx, cy, r, on = 1) {
      for (let dy = -r; dy <= r; dy++)
        for (let dx = -r; dx <= r; dx++)
          if (dx * dx + dy * dy <= r * r) api.px(cx + dx, cy + dy, on);
    },
    filledRoundRect(x, y, w, h, r, on = 1) {
      for (let dy = 0; dy < h; dy++) {
        for (let dx = 0; dx < w; dx++) {
          let cx2, cy2;
          if (dx < r - 1) cx2 = r; else if (dx >= w - r) cx2 = w - r - 1; else cx2 = dx;
          if (dy < r - 1) cy2 = r; else if (dy >= h - r) cy2 = h - r - 1; else cy2 = dy;
          const ddx = dx - cx2, ddy = dy - cy2;
          if (ddx * ddx + ddy * ddy <= r * r) api.px(x + dx, y + dy, on);
        }
      }
    },
    thickRoundRect(x, y, w, h, r, thickness = 2) {
      api.filledRoundRect(x, y, w, h, r, 1);
      api.filledRoundRect(
        x + thickness, y + thickness,
        w - 2 * thickness, h - 2 * thickness,
        Math.max(0, r - thickness), 0
      );
    },
  };
  return api;
}

export function countOn(b) { return b.buf.reduce((s, v) => s + v, 0); }

export function render(b) {
  // ASCII '#' / '.' string view, 32 lines of 64 chars. Used by snapshot tests.
  const rows = [];
  for (let y = 0; y < 32; y++) {
    let row = '';
    for (let x = 0; x < 64; x++) row += b.buf[y * 64 + x] ? '#' : '.';
    rows.push(row);
  }
  return rows.join('\n');
}
