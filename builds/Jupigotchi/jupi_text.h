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

// ---- Big 6x10 font for NEED N flash card ----
// 13 glyphs (N E D + 10 digits) stored in PROGMEM. ~130 B of data + ~80 B of code.
// Pixel bits per row: b7 = leftmost column ... b2 = rightmost column. b1/b0 unused.

constexpr uint8_t BIG_GLYPH_W    = 6;
constexpr uint8_t BIG_GLYPH_H    = 10;
constexpr uint8_t BIG_GLYPH_STEP = 7;   // glyph width + 1 px kern
constexpr uint8_t BIG_SPACE_W    = 4;

static const uint8_t BIG_FONT[] PROGMEM = {
  // 'N' (idx 0)
  0x84, 0xC4, 0xC4, 0xA4, 0xA4, 0x94, 0x94, 0x8C, 0x8C, 0x84,
  // 'E' (idx 1)
  0xFC, 0x80, 0x80, 0x80, 0xF8, 0xF8, 0x80, 0x80, 0x80, 0xFC,
  // 'D' (idx 2)
  0xF0, 0x88, 0x84, 0x84, 0x84, 0x84, 0x84, 0x84, 0x88, 0xF0,
  // '0' (idx 3)
  0x78, 0xCC, 0x84, 0x84, 0x84, 0x84, 0x84, 0x84, 0xCC, 0x78,
  // '1' (idx 4)
  0x30, 0x70, 0xF0, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0xFC,
  // '2' (idx 5)
  0x78, 0xCC, 0x84, 0x0C, 0x18, 0x30, 0x60, 0xC0, 0xC0, 0xFC,
  // '3' (idx 6)
  0x78, 0xCC, 0x0C, 0x0C, 0x78, 0x78, 0x0C, 0x0C, 0xCC, 0x78,
  // '4' (idx 7)
  0x18, 0x38, 0x78, 0xD8, 0x98, 0xFC, 0x18, 0x18, 0x18, 0x18,
  // '5' (idx 8)
  0xFC, 0x80, 0x80, 0x80, 0xF8, 0xF8, 0x0C, 0x0C, 0xCC, 0x78,
  // '6' (idx 9)
  0x3C, 0x60, 0x80, 0x80, 0xF8, 0xCC, 0x84, 0x84, 0xCC, 0x78,
  // '7' (idx 10)
  0xFC, 0x84, 0x08, 0x08, 0x10, 0x10, 0x20, 0x20, 0x40, 0x40,
  // '8' (idx 11)
  0x78, 0xCC, 0x84, 0x84, 0xCC, 0xCC, 0x84, 0x84, 0xCC, 0x78,
  // '9' (idx 12)
  0x78, 0xCC, 0x84, 0xCC, 0x78, 0x0C, 0x0C, 0x0C, 0xCC, 0x78,
};

inline int8_t big_index(char c) {
  switch (c) {
    case 'N': return 0;
    case 'E': return 1;
    case 'D': return 2;
    case '0': return 3;
    case '1': return 4;
    case '2': return 5;
    case '3': return 6;
    case '4': return 7;
    case '5': return 8;
    case '6': return 9;
    case '7': return 10;
    case '8': return 11;
    case '9': return 12;
    default: return -1;
  }
}

inline void draw_big_glyph(uint8_t x, uint8_t y, char c) {
  int8_t idx = big_index(c);
  if (idx < 0) return;
  const uint8_t* base = &BIG_FONT[idx * BIG_GLYPH_H];
  for (uint8_t row = 0; row < BIG_GLYPH_H; row++) {
    uint8_t bits = pgm_read_byte(base + row);
    for (uint8_t col = 0; col < BIG_GLYPH_W; col++) {
      if (bits & (0x80 >> col)) u8g2.drawPixel(x + col, y + row);
    }
  }
}

inline void draw_big_text(uint8_t x, uint8_t y, const char* s) {
  while (*s) {
    if (*s == ' ') x += BIG_SPACE_W;
    else { draw_big_glyph(x, y, *s); x += BIG_GLYPH_STEP; }
    s++;
  }
}

inline uint8_t big_text_width(const char* s) {
  uint16_t w = 0;
  while (*s) {
    w += (*s == ' ') ? BIG_SPACE_W : BIG_GLYPH_STEP;
    s++;
  }
  return (w > 0) ? (uint8_t)(w - 1) : 0;   // drop trailing kern
}

} // namespace jupi
