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

// Uppercase letters used by the 6 menu actions: TRAIN HACK PATCH STATUS SLEEP RESET.
// Unique set: A C E H I K L N P R S T U = 13 glyphs.
static const uint8_t BIG_FONT[] PROGMEM = {
  // 'A' (idx 0)
  0x78, 0x78, 0xCC, 0xCC, 0xFC, 0xFC, 0xCC, 0xCC, 0xCC, 0xCC,
  // 'C' (idx 1)
  0x78, 0xCC, 0xC0, 0xC0, 0xC0, 0xC0, 0xC0, 0xC0, 0xCC, 0x78,
  // 'E' (idx 2)
  0xFC, 0x80, 0x80, 0x80, 0xF8, 0xF8, 0x80, 0x80, 0x80, 0xFC,
  // 'H' (idx 3)
  0xCC, 0xCC, 0xCC, 0xCC, 0xFC, 0xFC, 0xCC, 0xCC, 0xCC, 0xCC,
  // 'I' (idx 4)
  0xFC, 0xFC, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0xFC, 0xFC,
  // 'K' (idx 5)
  0xCC, 0xD8, 0xF0, 0xF0, 0xC0, 0xC0, 0xF0, 0xF0, 0xD8, 0xCC,
  // 'L' (idx 6)
  0xC0, 0xC0, 0xC0, 0xC0, 0xC0, 0xC0, 0xC0, 0xC0, 0xFC, 0xFC,
  // 'N' (idx 7)
  0x84, 0xC4, 0xC4, 0xA4, 0xA4, 0x94, 0x94, 0x8C, 0x8C, 0x84,
  // 'P' (idx 8)
  0xF8, 0xCC, 0xCC, 0xCC, 0xF8, 0xF8, 0xC0, 0xC0, 0xC0, 0xC0,
  // 'R' (idx 9)
  0xF8, 0xCC, 0xCC, 0xCC, 0xF8, 0xF8, 0xF0, 0xD8, 0xD8, 0xCC,
  // 'S' (idx 10)
  0x78, 0xCC, 0xC0, 0xC0, 0x78, 0x78, 0x0C, 0x0C, 0xCC, 0x78,
  // 'T' (idx 11)
  0xFC, 0xFC, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30,
  // 'U' (idx 12)
  0xCC, 0xCC, 0xCC, 0xCC, 0xCC, 0xCC, 0xCC, 0xCC, 0xCC, 0x78,
};

inline int8_t big_index(char c) {
  switch (c) {
    case 'A': return 0;
    case 'C': return 1;
    case 'E': return 2;
    case 'H': return 3;
    case 'I': return 4;
    case 'K': return 5;
    case 'L': return 6;
    case 'N': return 7;
    case 'P': return 8;
    case 'R': return 9;
    case 'S': return 10;
    case 'T': return 11;
    case 'U': return 12;
    default: return -1;
  }
}

// ---- Tiny xorshift16 PRNG — replaces Arduino random() (~150 B saved) ----
static uint16_t g_prng = 0xACE1;
inline uint16_t lrand() {
  g_prng ^= (uint16_t)(g_prng << 7);
  g_prng ^= (uint16_t)(g_prng >> 9);
  g_prng ^= (uint16_t)(g_prng << 8);
  return g_prng;
}
inline uint16_t lrand_range(uint16_t hi) { return hi ? (lrand() % hi) : 0; }
inline void lseed(uint16_t s) { g_prng = s ? s : 0xACE1; }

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
