#pragma once
#include <stdint.h>

// One controller at a time. Outputs are allowed only while armed. Anything that
// goes wrong disarms, and nothing re-arms by itself.
struct Link {
  static constexpr uint32_t TIMEOUT_MS = 2000;
  bool armed = false;
  uint32_t token = 0, lastBeat = 0;

  bool arm(bool switchOn, uint32_t now, uint32_t newToken) {
    if (!switchOn || armed || newToken == 0) return false;
    armed = true;
    token = newToken;
    lastBeat = now;
    return true;
  }
  bool owns(uint32_t t) const { return armed && t == token; }
  bool beat(uint32_t t, uint32_t now) {
    if (!owns(t)) return false;
    lastBeat = now;
    return true;
  }
  void stop() { armed = false; token = 0; }
  // Call every loop. Unsigned subtraction stays correct when millis() wraps.
  void tick(bool switchOn, uint32_t now) {
    if (armed && (!switchOn || now - lastBeat > TIMEOUT_MS)) stop();
  }
};
