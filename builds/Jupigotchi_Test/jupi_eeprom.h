#pragma once
#include <Arduino.h>
#include <EEPROM.h>

namespace jupi {

// Phase 1 reserves bytes 240..255 for the test pattern; Phase 2 owns 0..239.
constexpr uint8_t EEPROM_TEST_OFFSET = 240;
constexpr uint8_t EEPROM_TEST_LEN    = 16;

static const uint8_t EEPROM_TEST_PATTERN[EEPROM_TEST_LEN] = {
  0xA5, 0x5A, 0xDE, 0xAD, 0xBE, 0xEF, 0x01, 0x23,
  0x45, 0x67, 0x89, 0xAB, 0xCD, 0xEF, 0x00, 0xFF,
};

inline void eeprom_test_pattern_write() {
  for (uint8_t i = 0; i < EEPROM_TEST_LEN; i++) {
    EEPROM.update(EEPROM_TEST_OFFSET + i, EEPROM_TEST_PATTERN[i]);
  }
}

inline uint8_t eeprom_test_pattern_verify() {
  for (uint8_t i = 0; i < EEPROM_TEST_LEN; i++) {
    if (EEPROM.read(EEPROM_TEST_OFFSET + i) != EEPROM_TEST_PATTERN[i]) return i;
  }
  return 0xFF;
}

inline uint8_t eeprom_read_sentinel() { return EEPROM.read(0); }

} // namespace jupi
