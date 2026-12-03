#pragma once
#include <stdint.h>

// Wind patterns, speed cap, soft start and a recorder. Speeds are percentages;
// the output is kept in hundredths of a percent so slow ramps stay smooth.
enum Mode : uint8_t { WIND_IDLE, WIND_STEADY, WIND_BREEZE, WIND_GUSTY, WIND_STORM, WIND_PLAYBACK, WIND_COUNT };

inline uint32_t noise(uint32_t x) {
  x ^= x >> 16; x *= 0x7feb352du; x ^= x >> 15; x *= 0x846ca68bu;
  return x ^ (x >> 16);
}
// Smoothly varying value from 0 to 100, with a new random point every period.
inline int wander(uint32_t t, uint32_t period) {
  const int a = noise(t / period + 1) % 101, b = noise(t / period + 2) % 101;
  return a + (b - a) * (int)(t % period) / (int)period;
}
// Percentage of the chosen strength that a preset asks for at time t.
inline int shape(Mode mode, uint32_t t) {
  switch (mode) {
    case WIND_STEADY: return 100;
    case WIND_BREEZE: return 55 + wander(t, 4000) * 25 / 100;
    case WIND_GUSTY:  return 30 + wander(t, 2000) * 70 / 100;
    case WIND_STORM:  return 70 + wander(t, 700) * 30 / 100;
    default: return 0;
  }
}

struct Wind {
  static constexpr uint32_t SAMPLE_MS = 200, GUST_MS = 3000, FALL_S = 3;
  static constexpr int SAMPLES = 300;           // 60 seconds of recording

  Mode mode = WIND_IDLE;
  uint8_t level = 0, cap = 60, rampS = 8;
  int32_t output = 0;                           // 0..10000
  bool recording = false, gusting = false;
  uint8_t tape[SAMPLES] = {};
  int length = 0;
  uint32_t modeStart = 0, gustStart = 0, recordStart = 0, last = 0;

  bool set(uint32_t now, int newMode, int newLevel, int newCap, int newRamp) {
    if (newMode < 0 || newMode >= WIND_COUNT || newLevel < 0 || newLevel > 100) return false;
    if (newCap < 0 || newCap > 100 || newRamp < 3 || newRamp > 30) return false;
    if (newMode == WIND_PLAYBACK && length < 5) return false;
    if (recording && newMode != WIND_STEADY) recording = false;
    if (newMode != mode) modeStart = now;
    mode = (Mode)newMode; level = newLevel; cap = newCap; rampS = newRamp;
    return true;
  }
  // A short push to the speed cap. It still obeys the soft start.
  bool gust(uint32_t now) {
    if (mode == WIND_IDLE || gusting) return false;
    gusting = true;
    gustStart = now;
    return true;
  }
  // Records the strength slider. Recording runs in steady mode.
  bool record(uint32_t now, bool on) {
    if (!on) { const bool was = recording; recording = false; return was; }
    if (recording || mode != WIND_STEADY) return false;
    recording = true;
    length = 0;
    recordStart = now;
    return true;
  }
  int demand(uint32_t now) const {
    if (mode == WIND_IDLE) return 0;
    int want;
    if (mode == WIND_PLAYBACK) want = tape[((now - modeStart) / SAMPLE_MS) % length];
    else want = shape(mode, now - modeStart) * level / 100;
    if (gusting) want = 100;
    return want < cap ? want : cap;
  }
  void tick(uint32_t now) {
    uint32_t dt = now - last;
    last = now;
    if (dt > 100) dt = 100;                     // a stalled loop must not cause a jump
    if (gusting && now - gustStart >= GUST_MS) gusting = false;
    if (recording) {
      while (length < SAMPLES && now - recordStart >= length * SAMPLE_MS) tape[length++] = level;
      if (length >= SAMPLES) recording = false;
    }
    const int32_t target = demand(now) * 100;
    const int32_t up = 10 * dt / rampS, down = 10 * dt / FALL_S;
    if (output < target) output = output + up < target ? output + up : target;
    else if (output > target) output = output - down > target ? output - down : target;
  }
  // Immediate stop. The recording is kept.
  void stop() {
    mode = WIND_IDLE;
    level = 0;
    output = 0;
    recording = gusting = false;
  }
  bool running() const { return output >= 100; }  // run relay closes from 1 %
};
