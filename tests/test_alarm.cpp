// Tests the alarm logic on a laptop, no hardware needed.
//   g++ -std=c++11 -Wall -o test_alarm tests/test_alarm.cpp && ./test_alarm

#include <cstdio>
#include "../spray_alarm/alarm.h"

static int failures = 0;
static void check(bool ok, const char* name) {
  printf("%s  %s\n", ok ? "PASS" : "FAIL", name);
  if (!ok) failures++;
}

// Pretend clock that starts at 7:59, with the alarm set for 8:00.
struct Sim {
  SprayAlarm a;
  uint32_t start, now;
  bool button = false, wasPulling = false;
  int sprays = 0;
  explicit Sim(uint32_t s = 1000) : a(8, 0), start(s), now(s) {}

  void run(uint32_t ms) {
    for (uint32_t end = now + ms; now != end; now += 10) {
      int minute = (479 + (now - start) / 60000) % 1440;
      a.update(minute, button, now);
      bool p = a.pulling(now);
      if (p && !wasPulling) sprays++;
      wasPulling = p;
    }
  }
  void toAlarm() { run(60010); }
  void press() { button = true; run(200); button = false; run(200); }
};

int main() {
  { Sim s; s.run(59000);
    check(s.a.current() == SprayAlarm::WAITING && !s.a.beeping(s.now), "quiet before the alarm"); }
  { Sim s; s.toAlarm(); s.run(9000);
    check(s.a.current() == SprayAlarm::WARNING && s.sprays == 0, "warns first without spraying"); }
  { Sim s; s.toAlarm(); s.run(5000); s.press(); s.run(30000);
    check(s.a.current() == SprayAlarm::WAITING && s.sprays == 0, "button in the warning keeps you dry"); }
  { Sim s; s.toAlarm(); s.run(10000 + 14000);
    check(s.sprays == 3, "sprays every 5 seconds"); }
  { Sim s; s.toAlarm(); s.run(21000); s.press(); int n = s.sprays; s.run(120000);
    check(n > 0 && s.sprays == n, "button stops it and it stays off"); }
  { Sim s; s.toAlarm(); s.run(15000); s.button = true; s.run(20); s.button = false; s.run(100);
    check(s.a.current() == SprayAlarm::ATTACK, "a 20 ms flicker on the wire is ignored"); }
  { Sim s; s.button = true; s.toAlarm(); s.run(15000);
    check(s.a.current() == SprayAlarm::ATTACK, "a stuck button can't cancel the alarm"); }
  { Sim s; s.toAlarm(); s.run(300000);
    bool beepOnly = s.a.current() == SprayAlarm::BEEP_ONLY && s.sprays == 30;
    s.press();
    check(beepOnly && s.a.current() == SprayAlarm::WAITING, "stops spraying after 30, button still works"); }
  { Sim s; s.toAlarm(); s.run(2400000);
    check(s.a.current() == SprayAlarm::WAITING, "gives up beeping after 30 minutes"); }
  { Sim s; s.toAlarm(); s.press(); s.run(24u * 3600000u);
    check(s.a.current() == SprayAlarm::WARNING, "goes off again the next day"); }
  { SprayAlarm a(8, 0); for (uint32_t t = 0; t < 60000; t += 10) a.update(-1, false, t);
    check(a.current() == SprayAlarm::WAITING, "does nothing until it knows the time"); }
  { Sim s(0xFFFFFFFFu - 75000u); s.toAlarm(); s.run(24000);
    check(s.sprays == 3, "still works when the timer rolls over (49 days)"); }

  printf("\n%s\n", failures ? "Some tests failed." : "All tests passed.");
  return failures ? 1 : 0;
}
