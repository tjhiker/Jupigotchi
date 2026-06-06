#pragma once
#include <Arduino.h>
#include <stdlib.h>
#include <string.h>
#include "jupi_display.h"

namespace jupi {

inline char* fmt_u16(char* dst, uint16_t v) {
  utoa(v, dst, 10);
  while (*dst) dst++;
  return dst;
}
inline char* fmt_hex8(char* dst, uint8_t v) {
  static const char H[] = "0123456789ABCDEF";
  *dst++ = H[(v >> 4) & 0xF];
  *dst++ = H[v & 0xF];
  *dst = 0;
  return dst;
}

struct TinyGlyph { uint8_t rows[5]; };

// Glyph bits: b7 = leftmost column, b6 = middle, b5 = right. b4..b0 unused.
static const TinyGlyph TINY_FONT[] = {
  // 'M'
  {{0b10100000, 0b11100000, 0b11100000, 0b10100000, 0b10100000}},
  // 'O'
  {{0b01000000, 0b10100000, 0b10100000, 0b10100000, 0b01000000}},
  // 'D'
  {{0b11000000, 0b10100000, 0b10100000, 0b10100000, 0b11000000}},
  // 'T'
  {{0b11100000, 0b01000000, 0b01000000, 0b01000000, 0b01000000}},
  // 'R'
  {{0b11000000, 0b10100000, 0b11000000, 0b10100000, 0b10100000}},
  // 'N'
  {{0b10100000, 0b11100000, 0b11100000, 0b11100000, 0b10100000}},
  // 'G'
  {{0b01100000, 0b10000000, 0b10100000, 0b10100000, 0b01100000}},
  // 'E'
  {{0b11100000, 0b10000000, 0b11000000, 0b10000000, 0b11100000}},
  // 'X'
  {{0b10100000, 0b10100000, 0b01000000, 0b10100000, 0b10100000}},
  // 'P'
  {{0b11000000, 0b10100000, 0b11000000, 0b10000000, 0b10000000}},
};

inline int8_t tiny_index(char c) {
  switch (c) {
    case 'M': return 0; case 'O': return 1; case 'D': return 2;
    case 'T': return 3; case 'R': return 4; case 'N': return 5;
    case 'G': return 6; case 'E': return 7; case 'X': return 8;
    case 'P': return 9;
    default: return -1;
  }
}

inline void draw_tiny_glyph(uint8_t x, uint8_t y, char c) {
  int8_t idx = tiny_index(c);
  if (idx < 0) return;
  const TinyGlyph& g = TINY_FONT[idx];
  for (uint8_t row = 0; row < 5; row++) {
    uint8_t bits = g.rows[row];
    if (bits & 0b10000000) u8g2.drawPixel(x,     y + row);
    if (bits & 0b01000000) u8g2.drawPixel(x + 1, y + row);
    if (bits & 0b00100000) u8g2.drawPixel(x + 2, y + row);
  }
}

inline void draw_tiny_text(uint8_t x, uint8_t y, const char* s) {
  while (*s) {
    if (*s == ' ') {
      x += 4;
    } else {
      draw_tiny_glyph(x, y, *s);
      x += 4;
    }
    s++;
  }
}

} // namespace jupi
