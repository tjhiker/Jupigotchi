export const BODY_W = 34;
export const BODY_H = 24;
export const BODY_R = 8;
export const BODY_X = (64 - BODY_W) / 2;
export const BODY_Y = (32 - BODY_H) / 2;
export const FACE_CX = 32;
export const FACE_CY = BODY_Y + BODY_H / 2;

export function drawBody(b) {
  b.thickRoundRect(BODY_X, BODY_Y, BODY_W, BODY_H, BODY_R, 2);
}

export function drawBackground(b) {
  b.crossStar(4, 5);
  b.crossStar(59, 6);
  b.crossStar(58, 27);
}

export function drawGoggleEyes(b, dxEye = 0, dyEye = 0, hlDx = -1, hlDy = -1) {
  const eyeY = FACE_CY - 2 + dyEye;
  const eOff = 6;
  const lx = FACE_CX - eOff + dxEye;
  const rx = FACE_CX + eOff + dxEye;
  b.filledCircle(lx, eyeY, 3, 1);
  b.filledCircle(rx, eyeY, 3, 1);
  b.px(lx + hlDx, eyeY + hlDy, 0);
  b.px(rx + hlDx, eyeY + hlDy, 0);
  if (dyEye === 0) b.hline(lx + 3, rx - 3, eyeY, 1);
}

export function drawBlinkEyes(b) {
  const eyeY = FACE_CY - 2;
  const eOff = 6;
  b.hline(FACE_CX - eOff - 2, FACE_CX - eOff + 2, eyeY);
  b.hline(FACE_CX + eOff - 2, FACE_CX + eOff + 2, eyeY);
  b.px(FACE_CX - eOff - 2, eyeY + 1);
  b.px(FACE_CX - eOff + 2, eyeY + 1);
  b.px(FACE_CX + eOff - 2, eyeY + 1);
  b.px(FACE_CX + eOff + 2, eyeY + 1);
}

export function drawBoredEyes(b, dxEye = 0, dyEye = 0, hlDx = 1, hlDy = 1) {
  const eyeY = FACE_CY - 2 + dyEye;
  const eOff = 6;
  const lx = FACE_CX - eOff + dxEye;
  const rx = FACE_CX + eOff + dxEye;
  b.filledCircle(lx, eyeY, 3, 1);
  b.filledCircle(rx, eyeY, 3, 1);
  b.rect(lx - 3, eyeY - 3, 7, 2, 0);
  b.rect(rx - 3, eyeY - 3, 7, 2, 0);
  b.hline(lx - 3, lx + 3, eyeY - 1, 1);
  b.hline(rx - 3, rx + 3, eyeY - 1, 1);
  b.px(lx + hlDx, eyeY + hlDy, 0);
  b.px(rx + hlDx, eyeY + hlDy, 0);
  if (dyEye === 0) b.hline(lx + 3, rx - 3, eyeY, 1);
}

export function drawSadEyes(b, dxEye = 0, dyEye = 0, hlDx = -1, hlDy = -1) {
  const eyeY = FACE_CY - 1 + dyEye;
  const eOff = 6;
  const lx = FACE_CX - eOff + dxEye;
  const rx = FACE_CX + eOff + dxEye;
  b.filledCircle(lx, eyeY, 2, 1);
  b.filledCircle(rx, eyeY, 2, 1);
  b.px(lx - 2, eyeY - 1, 1); b.px(lx - 3, eyeY, 1);
  b.px(rx + 2, eyeY - 1, 1); b.px(rx + 3, eyeY, 1);
  b.px(lx + hlDx, eyeY + hlDy, 0);
  b.px(rx + hlDx, eyeY + hlDy, 0);
}

export function drawSadBlinkEyes(b) {
  const eyeY = FACE_CY - 1;
  const eOff = 6;
  b.px(FACE_CX - eOff - 2, eyeY); b.px(FACE_CX - eOff - 1, eyeY - 1);
  b.hline(FACE_CX - eOff, FACE_CX - eOff + 1, eyeY - 1);
  b.px(FACE_CX - eOff + 2, eyeY - 1); b.px(FACE_CX - eOff + 2, eyeY);
  b.px(FACE_CX + eOff - 2, eyeY); b.px(FACE_CX + eOff - 1, eyeY - 1);
  b.hline(FACE_CX + eOff, FACE_CX + eOff + 1, eyeY - 1);
  b.px(FACE_CX + eOff + 2, eyeY - 1); b.px(FACE_CX + eOff + 2, eyeY);
}

export function drawSunglasses(b, fillMode = 'full') {
  const eyeY = FACE_CY - 2;
  const lL = 22, lT = eyeY - 2, lW = 7, lH = 5;
  const rL = 34, rT = eyeY - 2, rW = 7, rH = 5;
  const lensOutline = (x, y, w, h) => {
    b.hline(x, x + w - 1, y);
    b.hline(x, x + w - 1, y + h - 1);
    b.vline(x, y, y + h - 1);
    b.vline(x + w - 1, y, y + h - 1);
  };
  const lensFill = (x, y, w, h) => b.rect(x + 1, y + 1, w - 2, h - 2, 1);
  const lensInterlace = (x, y, w, h, fromRow) => {
    for (let dy = fromRow; dy < h - 1; dy++)
      for (let dx = 1; dx < w - 1; dx++)
        if ((dx + dy) % 2 === 0) b.px(x + dx, y + dy, 1);
  };
  lensOutline(lL, lT, lW, lH);
  lensOutline(rL, rT, rW, rH);
  if (fillMode === 'full') { lensFill(lL, lT, lW, lH); lensFill(rL, rT, rW, rH); }
  else if (fillMode === 'half') { lensInterlace(lL, lT, lW, lH, 3); lensInterlace(rL, rT, rW, rH, 3); }
  else if (fillMode === 'full-interlaced') { lensInterlace(lL, lT, lW, lH, 1); lensInterlace(rL, rT, rW, rH, 1); }
  b.hline(lL + lW, rL - 1, eyeY);
  b.hline(BODY_X + 2, lL - 1, eyeY);
  b.hline(rL + rW, BODY_X + BODY_W - 3, eyeY);
}

export function smile(b) {
  b.px(FACE_CX - 3, FACE_CY + 4); b.px(FACE_CX - 2, FACE_CY + 5);
  b.hline(FACE_CX - 1, FACE_CX + 1, FACE_CY + 5);
  b.px(FACE_CX + 2, FACE_CY + 5); b.px(FACE_CX + 3, FACE_CY + 4);
}

export function flatMouth(b) { b.hline(FACE_CX - 3, FACE_CX + 3, FACE_CY + 5); }

export function frown(b) {
  b.px(FACE_CX - 3, FACE_CY + 6); b.px(FACE_CX - 2, FACE_CY + 5);
  b.hline(FACE_CX - 1, FACE_CX + 1, FACE_CY + 5);
  b.px(FACE_CX + 2, FACE_CY + 5); b.px(FACE_CX + 3, FACE_CY + 6);
}

export function smug(b) {
  b.hline(FACE_CX - 3, FACE_CX + 3, FACE_CY + 5);
  b.px(FACE_CX + 4, FACE_CY + 4);
}

// ===== Compact 32×32 character (used by Phase 2 mood frames) =====

export const COMPACT_W = 32;
export const COMPACT_H = 32;
export const COMPACT_BODY_W = 28;
export const COMPACT_BODY_H = 22;
export const COMPACT_BODY_R = 7;
export const COMPACT_BODY_X = (COMPACT_W - COMPACT_BODY_W) / 2;   // 2
export const COMPACT_BODY_Y = (COMPACT_H - COMPACT_BODY_H) / 2;   // 5
export const COMPACT_FACE_CX = 16;
export const COMPACT_FACE_CY = 16;

export function drawCompactBody(b) {
  b.thickRoundRect(COMPACT_BODY_X, COMPACT_BODY_Y, COMPACT_BODY_W, COMPACT_BODY_H, COMPACT_BODY_R, 2);
}

// Goggle eyes — same shape language as the 64×32 version, scaled down.
export function drawCompactGoggleEyes(b, dxEye = 0, dyEye = -1, hlDx = -1) {
  const eyeY = COMPACT_FACE_CY - 2 + dyEye;
  const eOff = 5;
  const lx = COMPACT_FACE_CX - eOff + dxEye;
  const rx = COMPACT_FACE_CX + eOff + dxEye;
  b.filledCircle(lx, eyeY, 3, 1);
  b.filledCircle(rx, eyeY, 3, 1);
  b.px(lx + hlDx, eyeY - 1, 0);
  b.px(rx + hlDx, eyeY - 1, 0);
  if (dyEye === -1) b.hline(lx + 3, rx - 3, eyeY + 1, 1);
}

export function drawCompactBlinkEyes(b) {
  const eyeY = COMPACT_FACE_CY - 3;
  const eOff = 5;
  b.hline(COMPACT_FACE_CX - eOff - 2, COMPACT_FACE_CX - eOff + 2, eyeY);
  b.hline(COMPACT_FACE_CX + eOff - 2, COMPACT_FACE_CX + eOff + 2, eyeY);
  b.px(COMPACT_FACE_CX - eOff - 2, eyeY + 1);
  b.px(COMPACT_FACE_CX - eOff + 2, eyeY + 1);
  b.px(COMPACT_FACE_CX + eOff - 2, eyeY + 1);
  b.px(COMPACT_FACE_CX + eOff + 2, eyeY + 1);
}

export function drawCompactSadEyes(b, dxEye = 0) {
  const eyeY = COMPACT_FACE_CY - 1;
  const eOff = 5;
  const lx = COMPACT_FACE_CX - eOff + dxEye;
  const rx = COMPACT_FACE_CX + eOff + dxEye;
  b.filledCircle(lx, eyeY, 2, 1);
  b.filledCircle(rx, eyeY, 2, 1);
  b.px(lx - 2, eyeY - 1, 1);
  b.px(rx + 2, eyeY - 1, 1);
}

export function drawCompactSadBlinkEyes(b) {
  const eyeY = COMPACT_FACE_CY - 1;
  const eOff = 5;
  b.px(COMPACT_FACE_CX - eOff - 2, eyeY); b.px(COMPACT_FACE_CX - eOff - 1, eyeY - 1);
  b.hline(COMPACT_FACE_CX - eOff, COMPACT_FACE_CX - eOff + 1, eyeY - 1);
  b.px(COMPACT_FACE_CX - eOff + 2, eyeY - 1); b.px(COMPACT_FACE_CX - eOff + 2, eyeY);
  b.px(COMPACT_FACE_CX + eOff - 2, eyeY); b.px(COMPACT_FACE_CX + eOff - 1, eyeY - 1);
  b.hline(COMPACT_FACE_CX + eOff, COMPACT_FACE_CX + eOff + 1, eyeY - 1);
  b.px(COMPACT_FACE_CX + eOff + 2, eyeY - 1); b.px(COMPACT_FACE_CX + eOff + 2, eyeY);
}

export function drawCompactSmile(b) {
  b.px(COMPACT_FACE_CX - 3, COMPACT_FACE_CY + 4);
  b.px(COMPACT_FACE_CX - 2, COMPACT_FACE_CY + 5);
  b.hline(COMPACT_FACE_CX - 1, COMPACT_FACE_CX + 1, COMPACT_FACE_CY + 5);
  b.px(COMPACT_FACE_CX + 2, COMPACT_FACE_CY + 5);
  b.px(COMPACT_FACE_CX + 3, COMPACT_FACE_CY + 4);
}

export function drawCompactFrown(b) {
  b.px(COMPACT_FACE_CX - 3, COMPACT_FACE_CY + 6);
  b.px(COMPACT_FACE_CX - 2, COMPACT_FACE_CY + 5);
  b.hline(COMPACT_FACE_CX - 1, COMPACT_FACE_CX + 1, COMPACT_FACE_CY + 5);
  b.px(COMPACT_FACE_CX + 2, COMPACT_FACE_CY + 5);
  b.px(COMPACT_FACE_CX + 3, COMPACT_FACE_CY + 6);
}
