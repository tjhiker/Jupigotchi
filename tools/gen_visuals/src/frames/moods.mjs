import { makeBmp } from '../bitmap.mjs';
import {
  drawBody, drawBackground, drawGoggleEyes, drawBlinkEyes, smile,
  drawBoredEyes, drawSadEyes, drawSadBlinkEyes, flatMouth, frown,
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

export function boredForward() {
  const b = makeBmp(); drawBackground(b); drawBody(b);
  drawBoredEyes(b, 0, 0); flatMouth(b); return b;
}
export function boredBlink() {
  const b = makeBmp(); drawBackground(b); drawBody(b);
  drawBlinkEyes(b); flatMouth(b); return b;
}
export function boredLookLeft() {
  const b = makeBmp(); drawBackground(b); drawBody(b);
  drawBoredEyes(b, -2, 0); flatMouth(b); return b;
}
export function boredLookUp() {
  const b = makeBmp(); drawBackground(b); drawBody(b);
  drawBoredEyes(b, 0, -1); flatMouth(b); return b;
}
export const bored = [boredForward, boredBlink, boredLookLeft, boredLookUp];

export function sadForward() {
  const b = makeBmp(); drawBackground(b); drawBody(b);
  drawSadEyes(b, 0, 0); frown(b); return b;
}
export function sadBlink() {
  const b = makeBmp(); drawBackground(b); drawBody(b);
  drawSadBlinkEyes(b); frown(b); return b;
}
export function sadLookLeft() {
  const b = makeBmp(); drawBackground(b); drawBody(b);
  drawSadEyes(b, -2, 0); frown(b); return b;
}
export function sadLookUp() {
  const b = makeBmp(); drawBackground(b); drawBody(b);
  drawSadEyes(b, 0, -1); frown(b); return b;
}
export const sad = [sadForward, sadBlink, sadLookLeft, sadLookUp];
