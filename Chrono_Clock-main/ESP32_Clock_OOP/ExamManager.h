#pragma once
#include <RTClib.h>
#include "Config.h"
#include "SettingsStore.h"
#include "BuzzerManager.h"

// Owns "exam mode" (a do-not-disturb window with start/end alerts and
// hourly / 30-15-5-1-minute-remaining reminders).
class ExamManager {
public:
  void begin(SettingsStore* store, BuzzerManager* buzzer) {
    _store = store; _buzzer = buzzer;
    if (!_store->loadExam(startHour, startMin, endHour, endMin, enabled, started)) {
      startHour = startMin = endHour = endMin = 0;
      enabled = started = false;
    }
  }

  void save() { _store->saveExam(startHour, startMin, endHour, endMin, enabled, started); }

  void enable()  { enabled = true; started = false; save(); }
  void disable() {
    enabled = started = false;
    alertActive = false;
    if (_buzzer) _buzzer->stop();
    _store->clearExam();
  }

  // Call once per second (guarded internally against repeat calls in the
  // same second) while exam mode is on.
  void update(const DateTime &now) {
    if (!enabled) return;
    uint8_t currentSecond = now.second();
    if (currentSecond == _lastSecond) return;
    _lastSecond = currentSecond;

    uint32_t startMins = (uint32_t)startHour * 60 + startMin;
    uint32_t endMins   = (uint32_t)endHour   * 60 + endMin;
    bool crossDay = endMins < startMins;
    if (crossDay) endMins += 1440;

    uint32_t currMins = (uint32_t)now.hour() * 60 + now.minute();
    if (crossDay && currMins < (startMins % 1440)) currMins += 1440;
    if (currMins >= endMins) return;

    uint32_t remainingMins = endMins - currMins;
    if (remainingMins == 1 && _buzzer) _buzzer->beep(BEEP_STOPWATCH_FREQ, 60);

    if (currentSecond != 0) return;

    if (!started && now.hour() == startHour && now.minute() == startMin) {
      fireAlert("START");
      started = true;
      save();
      return;
    }
    if (started && now.hour() == endHour && now.minute() == endMin) {
      fireAlert("TIME UP");
      return;
    }
    if (started) {
      uint32_t minsFromStart = currMins - startMins;
      if (minsFromStart % 60 == 0 && minsFromStart > 0 && currMins < endMins) {
        fireRemainingAlert(remainingMins);
        return;
      }
      if (remainingMins == 30 || remainingMins == 15 || remainingMins == 5 || remainingMins == 1) {
        fireRemainingAlert(remainingMins);
      }
    }
  }

  // Call every loop tick; auto-clears the alert banner after ~5s and, if
  // it was the "TIME UP" alert, ends exam mode.
  void updateAlertTimeout() {
    if (alertActive && millisDiff(millis(), alertStart) >= 5000) {
      if (_buzzer) _buzzer->stop();
      alertActive = false;
      alertShown  = false;
      if (strncmp(alertMessage, "TIME UP", 7) == 0) {
        enabled = started = false;
        save();
      }
    }
  }

  uint8_t startHour = 0, startMin = 0, endHour = 0, endMin = 0;
  bool    enabled = false, started = false;
  bool    alertActive = false;
  bool    alertShown  = false;
  unsigned long alertStart = 0;
  char    alertMessage[20] = "";

private:
  void fireAlert(const char* msg) {
    alertActive = true; alertShown = false; alertStart = millis();
    safeStringCopy(alertMessage, msg, sizeof(alertMessage));
    if (_buzzer) _buzzer->beep(BEEP_STOPWATCH_FREQ, 5000);
  }
  void fireRemainingAlert(uint32_t remainingMins) {
    char buf[20];
    snprintf(buf, sizeof(buf), "REM %d:%02d", (int)(remainingMins / 60), (int)(remainingMins % 60));
    fireAlert(buf);
  }

  uint8_t _lastSecond = 255;
  SettingsStore* _store  = nullptr;
  BuzzerManager* _buzzer = nullptr;
};
