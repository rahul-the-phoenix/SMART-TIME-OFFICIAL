#pragma once
#include <RTClib.h>
#include "Config.h"
#include "SettingsStore.h"
#include "BuzzerManager.h"

// Owns alarm state + persistence. `ringing` is exposed so the main sketch
// can route the display while the alarm is going off.
class AlarmManager {
public:
  void begin(SettingsStore* store, BuzzerManager* buzzer) {
    _store = store; _buzzer = buzzer;
    uint32_t skip;
    if (!_store->loadAlarm(hour12, minute, am, enabled, skip)) {
      hour12 = 12; minute = 0; am = true; enabled = false; skip = 0;
    }
    skipDay = skip;
  }

  void save() { _store->saveAlarm(hour12, minute, am, enabled, skipDay); }

  void setEnabled(bool en) { enabled = en; save(); }

  void skipToday(const DateTime &now) {
    skipDay = now.unixtime() / 86400UL;
    save();
  }

  // Returns true the instant the alarm should start ringing.
  bool checkTrigger(const DateTime &now, bool examActive, bool styleModeActive, bool clockOff) {
    if (!enabled || examActive || styleModeActive || clockOff || ringing) return false;
    uint32_t today = now.unixtime() / 86400UL;
    if (skipDay == today) return false;

    uint8_t hour24 = (am) ? (hour12 == 12 ? 0 : hour12) : (hour12 == 12 ? 12 : hour12 + 12);
    if (now.hour() == hour24 && now.minute() == minute && now.second() == 0) {
      ringing = true;
      return true;
    }
    return false;
  }

  void stop() {
    if (_buzzer) _buzzer->stop();
    ringing = false;
  }

  void disableAndStop() {
    stop();
    enabled = false;
    save();
  }

  uint8_t  hour12  = 12;
  uint8_t  minute  = 0;
  bool     am      = true;
  bool     enabled = false;
  bool     ringing = false;
  uint32_t skipDay = 0;

private:
  SettingsStore* _store  = nullptr;
  BuzzerManager* _buzzer = nullptr;
};
