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

inline void draw_progress_bar(uint8_t x, uint8_t y, uint8_t w, uint8_t h, uint8_t value, uint8_t maxValue) {
  u8g2.drawFrame(x, y, w, h);
  if (value > maxValue) value = maxValue;
  uint8_t fill = (uint16_t)(w - 2) * value / maxValue;
  if (fill > 0) u8g2.drawBox(x + 1, y + 1, fill, h - 2);
}

inline void draw_footer(uint8_t n, uint8_t total, const char* label) {
  char buf[20];
  snprintf(buf, sizeof(buf), "[%u/%u] %s", n, total, label);
  u8g2.drawStr(0, 31, buf);
}

inline void draw_bitmap(uint8_t x, uint8_t y, const uint8_t* xbmp) {
  u8g2.drawXBMP(x, y, 64, 32, xbmp);
}

inline void draw_mini_bitmap(uint8_t x, uint8_t y, const uint8_t* xbmp, uint8_t w, uint8_t h) {
  u8g2.drawXBMP(x, y, w, h, xbmp);
}

} // namespace jupi
