#pragma once
#include <Arduino.h>
#include <EEPROM.h>
#include "jupi_state.h"

namespace jupi {

constexpr uint8_t EE_OFFSET_MAGIC = 0;
constexpr uint8_t EE_OFFSET_HAPP  = 1;
constexpr uint8_t EE_OFFSET_TRNG  = 2;
constexpr uint8_t EE_OFFSET_EXPR  = 3;
constexpr uint8_t EE_MAGIC        = 0xA5;

inline void state_save() {
  EEPROM.update(EE_OFFSET_MAGIC, EE_MAGIC);
  EEPROM.update(EE_OFFSET_HAPP,  g_state.happiness);
  EEPROM.update(EE_OFFSET_TRNG,  g_state.training);
  EEPROM.update(EE_OFFSET_EXPR,  g_state.experience);
}

inline bool state_load() {
  uint8_t magic = EEPROM.read(EE_OFFSET_MAGIC);
  if (magic != EE_MAGIC) return false;
  g_state.happiness  = EEPROM.read(EE_OFFSET_HAPP);
  g_state.training   = EEPROM.read(EE_OFFSET_TRNG);
  g_state.experience = EEPROM.read(EE_OFFSET_EXPR);
  if (g_state.happiness  < 1 || g_state.happiness  > 20) g_state.happiness  = 20;
  if (g_state.training   > 20) g_state.training   = 0;
  if (g_state.experience > 20) g_state.experience = 0;
  return true;
}

} // namespace jupi
