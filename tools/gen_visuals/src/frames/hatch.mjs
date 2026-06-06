import { makeBmp } from '../bitmap.mjs';
import { drawBackground } from '../character.mjs';

const EGG_CX = 32;
const EGG = { rxTop: 12, rxBot: 11, ryTop: 14, ryBot: 13 };

function drawEgg(b, dy = 0) {
  b.eggOutline(EGG_CX, 16 + dy, EGG.rxTop, EGG.rxBot, EGG.ryTop, EGG.ryBot);
}

function eb1() { const b = makeBmp(); drawBackground(b); drawEgg(b, 0); return b; }
function eb2() { const b = makeBmp(); drawBackground(b); drawEgg(b, 2); return b; }

function hc1() {
  const b = makeBmp(); drawBackground(b); drawEgg(b, 0);
  b.polyline([[30, 6], [31, 8], [30, 10], [32, 12]]);
  b.polyline([[34, 10], [35, 12], [34, 14]]);
  return b;
}

function hc2() {
  const b = makeBmp(); drawBackground(b); drawEgg(b, 0);
  b.polyline([[26, 4], [28, 7], [27, 10], [29, 13], [28, 16], [30, 18]]);
  b.polyline([[28, 7], [25, 9]]);
  b.polyline([[32, 6], [33, 9], [35, 12], [34, 15]]);
  b.polyline([[35, 12], [38, 13]]);
  b.polyline([[30, 18], [27, 20]]);
  return b;
}

function hc3() {
  const b = makeBmp(); drawBackground(b); drawEgg(b, 0);
  for (let dy = -EGG.ryTop; dy <= -3; dy++) {
    for (let dx = -10; dx <= 10; dx++) {
      b.px(EGG_CX + dx, 16 + dy, 0);
    }
  }
  const jagged = [
    [22,8],[22,9],[22,10],[22,11],[22,12],[22,13],[22,14],
    [23,6],[23,7],[23,8],[23,14],[23,15],
    [24,5],[24,14],
    [25,4],[25,14],
    [26,3],[27,4],[28,3],[29,4],
    [34,4],[35,3],[36,4],[37,3],
    [39,5],[39,14],
    [40,6],[40,7],[40,8],[40,14],[40,15],
    [41,8],[41,9],[41,10],[41,11],[41,12],[41,13],[41,14],
  ];
  for (const [x, y] of jagged) b.px(x, y, 1);
  b.px(20, 4); b.px(19, 5);
  b.px(31, 1); b.px(32, 2);
  b.px(44, 5); b.px(45, 4);
  b.px(28, 12); b.px(29, 12);
  b.px(34, 12); b.px(35, 12);
  return b;
}

export const eggBounce = [eb1, eb2];
// hatch[3] is intentionally null; the consumer aliases happy[0] for the final frame.
export const hatch = [hc1, hc2, hc3, null];
