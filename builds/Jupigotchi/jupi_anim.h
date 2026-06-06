#pragma once
#include <Arduino.h>

// Animation-table entry. Must live in a header (not in the .ino) so the
// Arduino auto-prototype generator can see the type when it emits the
// forward declaration for play_anim().
namespace jupi {

struct AnimFrame {
  const uint8_t* xbmp;
  uint16_t       holdMs;
};

} // namespace jupi
