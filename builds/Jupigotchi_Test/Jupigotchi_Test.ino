#include <Arduino.h>
#include "jupi_pins.h"
#include "jupi_display.h"
#include "jupi_leds.h"
#include "jupi_buttons.h"
#include "jupi_eeprom.h"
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

// ---- Stub test implementations (replaced in Tasks 20–25) ----

void test_boot_selftest() {
  display_clear();
  draw_centered_text(8, "STUB BOOT");
  draw_footer(1, NUM_TESTS, "BOOT");
  display_send();
  while (!test_time_up(TESTS[0].durationMs)) {
    if (poll_universal_controls()) return;
  }
}
void test_leds() {
  display_clear();
  draw_centered_text(8, "STUB LED");
  draw_footer(2, NUM_TESTS, "LED");
  display_send();
  while (!test_time_up(TESTS[1].durationMs)) {
    if (poll_universal_controls()) return;
  }
}
void test_screen()           { while (!test_time_up(TESTS[2].durationMs)) if (poll_universal_controls()) return; }
void test_buttons()          { while (!test_time_up(TESTS[3].durationMs)) if (poll_universal_controls()) return; }
void test_eeprom()           { while (!test_time_up(TESTS[4].durationMs)) if (poll_universal_controls()) return; }
void test_animation_viewer() { while (!test_time_up(TESTS[5].durationMs)) if (poll_universal_controls()) return; }
