export function makeBmp(w = 64, h = 32) {
  const buf = new Uint8Array(w * h);
  const api = {
    buf,
    w,
    h,
    px(x, y, on = 1) {
      if (x < 0 || x >= w || y < 0 || y >= h) return;
      buf[y * w + x] = on;
    },
    rect(x, y, rw, rh, on = 1) {
      for (let dy = 0; dy < rh; dy++)
        for (let dx = 0; dx < rw; dx++)
          api.px(x + dx, y + dy, on);
    },
    hline(x1, x2, y, on = 1) { for (let x = x1; x <= x2; x++) api.px(x, y, on); },
    vline(x, y1, y2, on = 1) { for (let y = y1; y <= y2; y++) api.px(x, y, on); },
    filledCircle(cx, cy, r, on = 1) {
      for (let dy = -r; dy <= r; dy++)
        for (let dx = -r; dx <= r; dx++)
          if (dx * dx + dy * dy <= r * r) api.px(cx + dx, cy + dy, on);
    },
    filledRoundRect(x, y, rw, rh, r, on = 1) {
      for (let dy = 0; dy < rh; dy++) {
        for (let dx = 0; dx < rw; dx++) {
          let cx2, cy2;
          if (dx < r) cx2 = r; else if (dx >= rw - r) cx2 = rw - r - 1; else cx2 = dx;
          if (dy < r) cy2 = r; else if (dy >= rh - r) cy2 = rh - r - 1; else cy2 = dy;
          const ddx = dx - cx2, ddy = dy - cy2;
          if (ddx * ddx + ddy * ddy <= r * r) api.px(x + dx, y + dy, on);
        }
      }
    },
    thickRoundRect(x, y, rw, rh, r, thickness = 2) {
      api.filledRoundRect(x, y, rw, rh, r, 1);
      api.filledRoundRect(x + thickness, y + thickness,
        rw - 2 * thickness, rh - 2 * thickness,
        Math.max(0, r - thickness), 0);
    },
    line(x1, y1, x2, y2) {
      const dx = Math.abs(x2 - x1), sx = x1 < x2 ? 1 : -1;
      const dy = -Math.abs(y2 - y1), sy = y1 < y2 ? 1 : -1;
      let err = dx + dy;
      let x = x1, y = y1;
      while (true) {
        api.px(x, y, 1);
        if (x === x2 && y === y2) break;
        const e2 = 2 * err;
        if (e2 >= dy) { err += dy; x += sx; }
        if (e2 <= dx) { err += dx; y += sy; }
      }
    },
    polyline(points) {
      for (let i = 1; i < points.length; i++) {
        api.line(points[i - 1][0], points[i - 1][1], points[i][0], points[i][1]);
      }
    },
    crossStar(cx, cy) {
      api.px(cx, cy);
      api.px(cx - 1, cy); api.px(cx + 1, cy);
      api.px(cx, cy - 1); api.px(cx, cy + 1);
    },
    eggOutline(cx, cy, rxTop, rxBot, ryTop, ryBot) {
      const inOuter = (dx, dy) => {
        const rx = dy <= 0 ? rxTop : rxBot;
        const ry = dy <= 0 ? ryTop : ryBot;
        return (dx * dx) / (rx * rx) + (dy * dy) / (ry * ry) <= 1.0;
      };
      const inInner = (dx, dy) => {
        const rx = dy <= 0 ? rxTop - 2 : rxBot - 2;
        const ry = dy <= 0 ? ryTop - 2 : ryBot - 2;
        if (rx < 1 || ry < 1) return false;
        return (dx * dx) / (rx * rx) + (dy * dy) / (ry * ry) <= 1.0;
      };
      for (let dy = -ryTop; dy <= ryBot; dy++) {
        for (let dx = -Math.max(rxTop, rxBot); dx <= Math.max(rxTop, rxBot); dx++) {
          if (inOuter(dx, dy) && !inInner(dx, dy)) api.px(cx + dx, cy + dy, 1);
        }
      }
    },
  };
  return api;
}

export function makeCompactBmp() { return makeBmp(32, 32); }

export function countOn(b) { return b.buf.reduce((s, v) => s + v, 0); }

export function render(b) {
  const rows = [];
  for (let y = 0; y < b.h; y++) {
    let row = '';
    for (let x = 0; x < b.w; x++) row += b.buf[y * b.w + x] ? '#' : '.';
    rows.push(row);
  }
  return rows.join('\n');
}
