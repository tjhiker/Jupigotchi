import { makeCompactBmp } from '../bitmap.mjs';
import {
  drawCompactBody, drawCompactGoggleEyes, drawCompactBlinkEyes,
  drawCompactSadEyes, drawCompactSadBlinkEyes,
  drawCompactSmile, drawCompactFrown,
} from '../character.mjs';

// ====== Happy (3 frames) ======
export function happyForward() {
  const b = makeCompactBmp();
  drawCompactBody(b);
  drawCompactGoggleEyes(b, 0, -1, -1);
  drawCompactSmile(b);
  return b;
}
export function happyBlink() {
  const b = makeCompactBmp();
  drawCompactBody(b);
  drawCompactBlinkEyes(b);
  drawCompactSmile(b);
  return b;
}
export function happyLookLeft() {
  const b = makeCompactBmp();
  drawCompactBody(b);
  drawCompactGoggleEyes(b, -2, -1, +1);
  drawCompactSmile(b);
  return b;
}
export const happy = [happyForward, happyBlink, happyLookLeft];

// ====== Sad (3 frames) ======
export function sadForward() {
  const b = makeCompactBmp();
  drawCompactBody(b);
  drawCompactSadEyes(b, 0);
  drawCompactFrown(b);
  return b;
}
export function sadBlink() {
  const b = makeCompactBmp();
  drawCompactBody(b);
  drawCompactSadBlinkEyes(b);
  drawCompactFrown(b);
  return b;
}
export function sadLookLeft() {
  const b = makeCompactBmp();
  drawCompactBody(b);
  drawCompactSadEyes(b, -2);
  drawCompactFrown(b);
  return b;
}
export const sad = [sadForward, sadBlink, sadLookLeft];
