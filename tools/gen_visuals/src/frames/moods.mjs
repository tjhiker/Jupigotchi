import { makeBmp } from '../bitmap.mjs';
import {
  drawBody, drawBackground, drawGoggleEyes, drawBlinkEyes, smile,
} from '../character.mjs';

export function happyForward() {
  const b = makeBmp();
  drawBackground(b);
  drawBody(b);
  drawGoggleEyes(b, 0, 0, -1, -1);
  smile(b);
  return b;
}
export function happyBlink() {
  const b = makeBmp();
  drawBackground(b);
  drawBody(b);
  drawBlinkEyes(b);
  smile(b);
  return b;
}
export function happyLookLeft() {
  const b = makeBmp();
  drawBackground(b);
  drawBody(b);
  drawGoggleEyes(b, -2, 0, +1, -1);
  smile(b);
  return b;
}
export function happyLookUp() {
  const b = makeBmp();
  drawBackground(b);
  drawBody(b);
  drawGoggleEyes(b, 0, -1, -1, +1);
  smile(b);
  return b;
}
export const happy = [happyForward, happyBlink, happyLookLeft, happyLookUp];
