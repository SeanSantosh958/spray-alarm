// Alarm logic. Plain C++ with no Arduino code, so it can be tested on a laptop.
//
//   WAITING   -> nothing happens until the alarm time
//   WARNING   -> beeps, giving you a chance to get up dry
//   ATTACK    -> sprays every few seconds
//   BEEP_ONLY -> spray limit reached, so it only beeps
//
// Pressing the button is the only way to stop it. There is no snooze.

#pragma once
#include <stdint.h>

class SprayAlarm {
 public:
  enum State { WAITING, WARNING, ATTACK, BEEP_ONLY };

  static const uint32_t WARNING_MS = 10000;      // beeping before the first spray
  static const uint32_t SPRAY_EVERY_MS = 5000;   // time between sprays
  static const uint32_t PULL_MS = 500;           // how long the trigger is held
  static const uint32_t DEBOUNCE_MS = 50;        // ignore button flickers
  static const uint32_t BEEP_MAX_MS = 1800000;   // give up after 30 minutes
  static const int MAX_SPRAYS = 30;              // so it can't soak the bed

  SprayAlarm(int hour, int minute) : alarmMinute(hour * 60 + minute) {}

  // minuteOfDay: 0 to 1439, or -1 if the time isn't known yet.
  void update(int minuteOfDay, bool buttonDown, uint32_t now) {
    bool pressed = freshPress(buttonDown, now);

    // Only start when the clock changes to the alarm minute.
    // Otherwise it would start again right after you stop it.
    bool alarmTime = minuteOfDay == alarmMinute && lastMinute != alarmMinute;
    if (minuteOfDay >= 0) lastMinute = minuteOfDay;

    if (state == WAITING) {
      if (alarmTime) enter(WARNING, now);
      return;
    }

    if (pressed) {
      enter(WAITING, now);
      return;
    }

    uint32_t elapsed = now - stateStart;
    if (state == WARNING && elapsed >= WARNING_MS) {
      enter(ATTACK, now);
    } else if (state == ATTACK && elapsed >= MAX_SPRAYS * SPRAY_EVERY_MS) {
      enter(BEEP_ONLY, now);
    } else if (state == BEEP_ONLY && elapsed >= BEEP_MAX_MS) {
      enter(WAITING, now);
    }
  }

  State current() const { return state; }

  // Should the motor be pulling the trigger right now?
  bool pulling(uint32_t now) const {
    return state == ATTACK && (now - stateStart) % SPRAY_EVERY_MS < PULL_MS;
  }

  // Half a second on, half a second off.
  bool beeping(uint32_t now) const {
    return state != WAITING && (now - stateStart) % 1000 < 500;
  }

 private:
  int alarmMinute;
  int lastMinute = -1;
  State state = WAITING;
  uint32_t stateStart = 0;

  bool rawDown = false;
  bool stableDown = false;
  uint32_t rawSince = 0;

  void enter(State next, uint32_t now) {
    state = next;
    stateStart = now;
  }

  // True once per press. A stuck button doesn't count as a new press,
  // so it can't silently cancel the alarm.
  bool freshPress(bool down, uint32_t now) {
    if (down != rawDown) {
      rawDown = down;
      rawSince = now;
    }
    if (rawDown != stableDown && now - rawSince >= DEBOUNCE_MS) {
      stableDown = rawDown;
      return stableDown;
    }
    return false;
  }
};
