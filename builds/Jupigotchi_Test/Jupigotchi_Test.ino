#include <Arduino.h>
#include "jupi_pins.h"
#include "jupi_display.h"
#include "jupi_leds.h"
#include "jupi_buttons.h"
#include "jupi_eeprom.h"
#include "jupi_anim.h"
#include "jupi_visuals.h"

using namespace jupi;

// Forward declarations of each test.
void test_boot_selftest();
void test_leds();
void test_screen();
void test_buttons();
void test_eeprom();
void test_animation_viewer();

struct TestEntry {
  const char* name;
  void (*run)();
  uint32_t durationMs;
};

static const TestEntry TESTS[] = {
  { "BOOT",   test_boot_selftest,    3000 },
  { "LED",    test_leds,             8000 },
  { "SCREEN", test_screen,           5000 },
  { "BUTTON", test_buttons,         30000 },
  { "EEPROM", test_eeprom,           3000 },
  { "ANIM",   test_animation_viewer, 60000 },
};
constexpr uint8_t NUM_TESTS = sizeof(TESTS) / sizeof(TESTS[0]);

static uint8_t g_currentTest = 0;
static uint32_t g_testStartMs = 0;
inline uint32_t test_elapsed() { return millis() - g_testStartMs; }
inline bool     test_time_up(uint32_t durationMs) { return test_elapsed() >= durationMs; }

inline uint8_t poll_universal_controls() {
  if (both_held(1000)) return 3;
  if (buttons_pressed(BTN_IDX_MODE))   return 1;
  if (buttons_pressed(BTN_IDX_SELECT)) return 2;
  return 0;
}

inline void show_title(const char* label, uint8_t idx) {
  display_clear();
  draw_centered_text(10, "JUPIGOTCHI");
  draw_centered_text(20, "PHASE 1 TEST");
  draw_footer(idx + 1, NUM_TESTS, label);
  display_send();
}

void setup() {
  display_init();
  leds_init();
  buttons_init();
  buttons_calibrate();
}

void loop() {
  const TestEntry& t = TESTS[g_currentTest];
  show_title(t.name, g_currentTest);
  delay(1500);
  g_testStartMs = millis();
  t.run();
  g_currentTest = (g_currentTest + 1) % NUM_TESTS;
}

// ---- Test implementations (Tasks 20–24) + stub (Task 25) ----

// Task 20: Boot self-test
static bool oled_detected() {
  return u8g2.getDisplayHeight() == 32;
}

void test_boot_selftest() {
  display_clear();
  draw_centered_text(6, "BOOT SELF-TEST");
  char line[20];
  snprintf(line, sizeof(line), "OLED:   %s", oled_detected() ? "OK" : "FAIL");
  u8g2.drawStr(0, 14, line);
  snprintf(line, sizeof(line), "EE[0]:  0x%02X", eeprom_read_sentinel());
  u8g2.drawStr(0, 22, line);
  draw_footer(1, NUM_TESTS, "BOOT");
  display_send();
  while (!test_time_up(TESTS[0].durationMs)) {
    if (poll_universal_controls()) return;
  }
}

// Task 21: LED test
void test_leds() {
  display_clear();
  draw_centered_text(8, "LED TEST");
  draw_centered_text(18, "L > C > R");
  draw_footer(2, NUM_TESTS, "LED");
  display_send();
  // Phase A: each LED solo, 500 ms each
  for (uint8_t i = 0; i < NUM_LEDS; i++) {
    leds_all_off();
    led_set(i, true);
    uint32_t until = millis() + 500;
    while ((int32_t)(millis() - until) < 0) {
      if (poll_universal_controls()) { leds_all_off(); return; }
    }
  }
  leds_all_off();
  // Phase B: training pattern (L->R fill)
  display_clear();
  draw_centered_text(8, "LED TEST");
  draw_centered_text(18, "TRAINING");
  draw_footer(2, NUM_TESTS, "LED");
  display_send();
  for (uint8_t s = 0; s < 6; s++) {
    leds_pattern_training_step(s);
    uint32_t until = millis() + 250;
    while ((int32_t)(millis() - until) < 0) {
      if (poll_universal_controls()) { leds_all_off(); return; }
    }
  }
  leds_all_off();
  // Phase C: patching pattern (outer<->center)
  display_clear();
  draw_centered_text(8, "LED TEST");
  draw_centered_text(18, "PATCHING");
  draw_footer(2, NUM_TESTS, "LED");
  display_send();
  for (uint8_t s = 0; s < 6; s++) {
    leds_pattern_patching_step(s);
    uint32_t until = millis() + 400;
    while ((int32_t)(millis() - until) < 0) {
      if (poll_universal_controls()) { leds_all_off(); return; }
    }
  }
  leds_all_off();
  // Phase D: hacking (random no-repeat) until time up
  display_clear();
  draw_centered_text(8, "LED TEST");
  draw_centered_text(18, "HACKING");
  draw_footer(2, NUM_TESTS, "LED");
  display_send();
  uint8_t prev = 255;
  while (!test_time_up(TESTS[1].durationMs)) {
    leds_pattern_hacking_step(&prev);
    uint32_t until = millis() + 250;
    while ((int32_t)(millis() - until) < 0) {
      if (poll_universal_controls()) { leds_all_off(); return; }
    }
  }
  leds_all_off();
}

// Task 22: Screen test
static void screen_fill_pattern(uint8_t mode) {
  u8g2.clearBuffer();
  switch (mode) {
    case 0: u8g2.drawBox(0, 0, 64, 32); break;
    case 1: break;
    case 2:
      for (uint8_t y = 0; y < 32; y++)
        for (uint8_t x = 0; x < 64; x++)
          if ((x ^ y) & 1) u8g2.drawPixel(x, y);
      break;
    case 3:
      for (uint8_t y = 0; y < 32; y++) u8g2.drawPixel(31, y);
      break;
    case 4:
      for (uint8_t x = 0; x < 64; x++) u8g2.drawPixel(x, 15);
      break;
    case 5:
      u8g2.drawFrame(0, 0, 64, 32);
      u8g2.drawLine(0, 0, 63, 31);
      u8g2.drawLine(63, 0, 0, 31);
      u8g2.drawPixel(0, 0); u8g2.drawPixel(63, 0);
      u8g2.drawPixel(0, 31); u8g2.drawPixel(63, 31);
      for (uint8_t step = 0; step < 8; step++) {
        uint8_t x0 = step * 8;
        for (uint8_t x = 0; x < 8; x++)
          for (uint8_t y = 24; y < 30; y++)
            if (((x + y) & 7) < step) u8g2.drawPixel(x0 + x, y);
      }
      break;
  }
  u8g2.sendBuffer();
}

void test_screen() {
  for (uint8_t mode = 0; mode < 6; mode++) {
    screen_fill_pattern(mode);
    uint32_t until = millis() + 800;
    while ((int32_t)(millis() - until) < 0) {
      if (poll_universal_controls()) return;
    }
  }
}

// Task 23: Button test
void test_buttons() {
  display_clear();
  draw_centered_text(12, "CALIBRATING...");
  draw_footer(4, NUM_TESTS, "BUTTON");
  display_send();
  buttons_calibrate();

  uint16_t tickCount[NUM_BUTTONS] = { 0, 0 };
  const uint16_t maxAdc = 1023;

  while (!test_time_up(TESTS[3].durationMs)) {
    if (poll_universal_controls()) return;
    if (buttons_pressed(BTN_IDX_MODE))   { tickCount[BTN_IDX_MODE]++; }
    if (buttons_pressed(BTN_IDX_SELECT)) { tickCount[BTN_IDX_SELECT]++; }

    uint16_t r0 = g_btn[BTN_IDX_MODE].lastRaw;
    uint16_t r1 = g_btn[BTN_IDX_SELECT].lastRaw;
    uint16_t base0 = buttons_baseline(BTN_IDX_MODE);
    uint16_t base1 = buttons_baseline(BTN_IDX_SELECT);
    uint16_t th0   = buttons_threshold(BTN_IDX_MODE);
    uint16_t th1   = buttons_threshold(BTN_IDX_SELECT);

    display_clear();
    char line[20];
    snprintf(line, sizeof(line), "M %4u/%4u", r0, base0);
    u8g2.drawStr(0, 6, line);
    snprintf(line, sizeof(line), "S %4u/%4u", r1, base1);
    u8g2.drawStr(0, 14, line);
    uint8_t fillM = (uint16_t)60 * r0 / maxAdc;
    uint8_t fillS = (uint16_t)60 * r1 / maxAdc;
    u8g2.drawFrame(0, 8, 62, 2);
    if (fillM > 0) u8g2.drawHLine(1, 9, fillM);
    u8g2.drawVLine(1 + (uint16_t)60 * th0 / maxAdc, 7, 4);
    u8g2.drawFrame(0, 16, 62, 2);
    if (fillS > 0) u8g2.drawHLine(1, 17, fillS);
    u8g2.drawVLine(1 + (uint16_t)60 * th1 / maxAdc, 15, 4);
    snprintf(line, sizeof(line), "M:%u  S:%u", tickCount[BTN_IDX_MODE], tickCount[BTN_IDX_SELECT]);
    u8g2.drawStr(0, 24, line);
    draw_footer(4, NUM_TESTS, "BUTTON");
    display_send();
  }
}

// Task 24: EEPROM test
void test_eeprom() {
  display_clear();
  draw_centered_text(6, "EEPROM TEST");
  display_send();
  eeprom_test_pattern_write();
  uint8_t result = eeprom_test_pattern_verify();

  display_clear();
  draw_centered_text(6, "EEPROM TEST");
  char line[20];
  if (result == 0xFF) {
    draw_centered_text(16, "PASS");
  } else {
    snprintf(line, sizeof(line), "FAIL @ %u", result);
    draw_centered_text(16, line);
  }
  draw_footer(5, NUM_TESTS, "EEPROM");
  display_send();

  while (!test_time_up(TESTS[4].durationMs)) {
    if (poll_universal_controls()) return;
  }
}

// Task 25: Animation viewer (AnimFrame struct lives in jupi_anim.h to satisfy
// the Arduino IDE's auto-prototype generator, which scans function signatures
// before any struct definitions in the .ino itself).
static bool play_anim(const AnimFrame* frames, uint8_t count, uint8_t cycles) {
  for (uint8_t c = 0; c < cycles; c++) {
    for (uint8_t i = 0; i < count; i++) {
      display_clear();
      draw_bitmap(0, 0, frames[i].xbmp);
      draw_footer(6, NUM_TESTS, "ANIM");
      display_send();
      uint32_t until = millis() + frames[i].holdMs;
      while ((int32_t)(millis() - until) < 0) {
        if (poll_universal_controls()) return false;
        if (test_time_up(TESTS[5].durationMs)) return false;
      }
    }
  }
  return true;
}

static const AnimFrame ANIM_EGG[] = {
  { egg_bounce[0], 500 }, { egg_bounce[1], 500 },
};
static const AnimFrame ANIM_HATCH[] = {
  { hatch_frames[0], 500 },
  { hatch_frames[1], 500 },
  { hatch_frames[2], 600 },
  { happy_frames[0], 1000 },
};
static const AnimFrame ANIM_HAPPY[] = {
  { happy_frames[0], 1200 }, { happy_frames[1], 250 },
  { happy_frames[0], 1200 }, { happy_frames[2], 1500 },
  { happy_frames[0], 1200 }, { happy_frames[3], 1500 },
};
static const AnimFrame ANIM_BORED[] = {
  { bored_frames[0], 1200 }, { bored_frames[1], 250 },
  { bored_frames[0], 1200 }, { bored_frames[2], 1500 },
  { bored_frames[0], 1200 }, { bored_frames[3], 1500 },
};
static const AnimFrame ANIM_SAD[] = {
  { sad_frames[0], 1200 }, { sad_frames[1], 250 },
  { sad_frames[0], 1200 }, { sad_frames[2], 1500 },
  { sad_frames[0], 1200 }, { sad_frames[3], 1500 },
};
static const AnimFrame ANIM_HACK[] = {
  { hack_frames[0], 250 }, { hack_frames[1], 250 }, { hack_frames[2], 250 },
};
static const AnimFrame ANIM_PATCH[] = {
  { patch_frames[0], 400 }, { patch_frames[1], 400 }, { patch_frames[2], 400 },
};
static const AnimFrame ANIM_TRAIN[] = {
  { train_frames[0], 400 }, { train_frames[1], 400 }, { train_frames[2], 400 },
};

void test_animation_viewer() {
  if (!play_anim(ANIM_EGG,   2, 4)) return;
  if (!play_anim(ANIM_HATCH, 4, 1)) return;
  if (!play_anim(ANIM_HAPPY, 6, 1)) return;
  if (!play_anim(ANIM_BORED, 6, 1)) return;
  if (!play_anim(ANIM_SAD,   6, 1)) return;
  if (!play_anim(ANIM_HACK,  3, 4)) return;
  if (!play_anim(ANIM_PATCH, 3, 4)) return;
  if (!play_anim(ANIM_TRAIN, 3, 4)) return;
}
