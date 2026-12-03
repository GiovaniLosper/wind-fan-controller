#include <cassert>
#include <cstdio>
#include "../firmware/wind_node/wind.h"
#include "../firmware/wind_node/link.h"

static void run(Wind &w, uint32_t from, uint32_t to) { for (uint32_t t = from; t <= to; t += 20) w.tick(t); }

int main() {
  Link l;
  assert(!l.arm(false, 0, 1) && l.arm(true, 0, 1));
  l.tick(true, 2001); assert(!l.armed);

  Wind w;                                                     // limits
  assert(!w.set(0, 6, 50, 60, 8) && !w.set(0, 1, 101, 60, 8) && !w.set(0, 1, 50, 60, 2));
  assert(!w.set(0, WIND_PLAYBACK, 50, 60, 8) && !w.gust(0));

  assert(w.set(0, WIND_STEADY, 100, 60, 10));                  // soft start and cap
  run(w, 0, 1000); assert(w.output > 900 && w.output <= 1000);
  run(w, 1020, 8000); assert(w.output == 6000 && w.running());
  w.tick(60000); assert(w.output == 6000);

  Wind s; s.set(0, WIND_STEADY, 100, 100, 10); s.tick(0);
  s.tick(5000); assert(s.output <= 100);                      // stalled loop cannot jump

  w.set(60000, WIND_IDLE, 0, 60, 10);                          // soft stop, then hard stop
  run(w, 60000, 61000); assert(w.output > 0 && w.output < 6000);
  w.stop(); assert(w.output == 0 && !w.running() && w.mode == WIND_IDLE);

  for (int m = WIND_BREEZE; m <= WIND_STORM; m++) {            // presets stay in range
    Wind p; p.set(0, m, 100, 45, 3);
    for (uint32_t t = 0; t < 60000; t += 20) { p.tick(t); assert(p.output >= 0 && p.output <= 4500); }
    assert(p.output > 0);
  }

  Wind g; g.set(0, WIND_STEADY, 20, 80, 3); run(g, 0, 3000);   // gust
  assert(g.gust(3000) && !g.gust(3001));
  run(g, 3000, 5900); assert(g.output > 2000 && g.output <= 8000);
  run(g, 5920, 10000); assert(!g.gusting && g.output == 2000);

  Wind r; assert(!r.record(0, true));                          // record and replay
  r.set(0, WIND_STEADY, 30, 100, 3); assert(r.record(0, true));
  run(r, 0, 1000); r.set(1000, WIND_STEADY, 70, 100, 3); run(r, 1020, 2000);
  assert(r.record(2000, false) && r.length >= 10 && r.tape[0] == 30 && r.tape[r.length - 1] == 70);
  r.stop(); assert(r.length >= 10);
  assert(r.set(5000, WIND_PLAYBACK, 0, 50, 3) && r.demand(5000) == 30 && r.demand(6500) == 50);

  Wind f; f.set(0, WIND_STEADY, 10, 100, 3); f.record(0, true);
  run(f, 0, 70000); assert(!f.recording && f.length == Wind::SAMPLES);
  puts("wind fan: all tests passed");
}
