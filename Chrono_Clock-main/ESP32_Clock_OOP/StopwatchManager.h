#pragma once
#include "Config.h"
#include "BuzzerManager.h"

// Countdown-style stopwatch/timer (the original firmware counts down from
// a set duration to zero, then alerts "TIME UP").
class StopwatchManager {
public:
  void begin(BuzzerManager* buzzer) { _buzzer = buzzer; }

  void setDuration(uint8_t h, uint8_t m, uint8_t s) {
    hours = h; minutes = m; seconds = s;
  }

  bool start() {
    totalTimeMs = ((uint32_t)hours * 3600000UL) + ((uint32_t)minutes * 60000UL) + ((uint32_t)seconds * 1000UL);
    if (totalTimeMs == 0) return false;
    startTime  = millis();
    running    = true;
    over       = false;
    initialDraw = true;
    return true;
  }

  void pause() {
    if (!running) return;
    unsigned long elapsed = millisDiff(millis(), startTime);
    if (elapsed < totalTimeMs) totalTimeMs -= elapsed;
    running = false;
  }

  void stopAndReset() {
    running = false;
    over    = false;
    if (_buzzer) _buzzer->stop();
  }

  // Call every loop tick while running. Returns true the instant time is up.
  bool update() {
    if (!running) return false;
    unsigned long elapsed = millisDiff(millis(), startTime);
    if (elapsed < totalTimeMs) {
      unsigned long rem = totalTimeMs - elapsed;
      remHours   = rem / 3600000UL;
      remMinutes = (rem % 3600000UL) / 60000UL;
      remSeconds = (rem % 60000UL) / 1000UL;
      return false;
    }
    running = false;
    over    = true;
    if (_buzzer) _buzzer->longBeep(BEEP_STOPWATCH_FREQ);
    return true;
  }

  uint8_t  hours = 0, minutes = 0, seconds = 0;
  uint8_t  remHours = 0, remMinutes = 0, remSeconds = 0;
  bool     running = false;
  bool     over    = false;
  bool     initialDraw = true;

private:
  unsigned long startTime   = 0;
  uint32_t      totalTimeMs = 0;
  BuzzerManager* _buzzer    = nullptr;
};
