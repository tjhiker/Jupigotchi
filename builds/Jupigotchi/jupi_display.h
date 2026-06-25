#pragma once
#include <Arduino.h>
#include <U8g2lib.h>
#include "jupi_pins.h"

// 64x32 full-buffer mode, software I2C
static U8G2_SSD1306_64X32_1F_F_SW_I2C u8g2(U8G2_R0, PIN_OLED_SCL, PIN_OLED_SDA, U8X8_PIN_NONE);

namespace jupi {

inline void display_init() {
  u8g2.begin();
  u8g2.setFont(u8g2_font_4x6_tr);
}

inline void display_clear() { u8g2.clearBuffer(); }
inline void display_send()  { u8g2.sendBuffer(); }

inline void draw_centered_text(uint8_t y, const char* s) {
  uint8_t w = u8g2.getStrWidth(s);
  int x = ((int)64 - (int)w) / 2;
  if (x < 0) x = 0;
  u8g2.drawStr((uint8_t)x, y, s);
}

inline void draw_footer(uint8_t n, uint8_t total, const char* label) {
  char buf[20];
  snprintf(buf, sizeof(buf), "[%u/%u] %s", n, total, label);
  u8g2.drawStr(0, 31, buf);
}

// ---- Full-screen frame decode (see jupi_visuals.h for the blob format) ----
// Each 64x32 frame is stored in PROGMEM as [flag][payload]: flag 0 = 256 raw
// bytes, flag 1 = PackBits.  We decode into one shared RAM scratch buffer and
// draw it with drawXBM (the RAM variant of drawXBMP).
static uint8_t g_frameBuf[256];

inline void decode_frame(const uint8_t* src) {
  uint8_t flag = pgm_read_byte(src++);
  if (flag == 0) { memcpy_P(g_frameBuf, src, 256); return; }
  uint16_t o = 0;
  while (o < 256) {
    int8_t n = (int8_t)pgm_read_byte(src++);
    if (n >= 0) {
      for (uint8_t k = 0; k <= (uint8_t)n && o < 256; k++) g_frameBuf[o++] = pgm_read_byte(src++);
    } else if (n != -128) {
      uint8_t v = pgm_read_byte(src++);
      for (uint8_t k = 0; k < (uint8_t)(1 - (int16_t)n) && o < 256; k++) g_frameBuf[o++] = v;
    }
  }
}

inline void draw_frame64(const uint8_t* src) {
  decode_frame(src);
  u8g2.drawXBM(0, 0, 64, 32, g_frameBuf);
}

} // namespace jupi
