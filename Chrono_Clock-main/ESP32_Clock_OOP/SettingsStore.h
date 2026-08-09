#pragma once
#include <Arduino.h>
#include <EEPROM.h>
#include "Config.h"
#include "BuzzerManager.h"

// All EEPROM read/write logic lives here, behind one class, using the
// non-overlapping memory map defined in Config.h (this is the fix for the
// original firmware's EEPROM address-overlap bug, where saved scrolling
// text corrupted saved animation speeds and vice versa).
class SettingsStore {
public:
  void begin(BuzzerManager* buzzer) { _buzzer = buzzer; EEPROM.begin(512); }

  // ---------- Alarm ----------
  void saveAlarm(uint8_t hour12, uint8_t minute, bool am, bool enabled, uint32_t skipDay) {
    EEPROM.write(EEPROM_ALARM_HOUR, hour12);
    EEPROM.write(EEPROM_ALARM_MINUTE, minute);
    EEPROM.write(EEPROM_ALARM_AM, am ? 1 : 0);
    EEPROM.write(EEPROM_ALARM_ENABLED, enabled ? 1 : 0);
    EEPROM.write(EEPROM_ALARM_MAGIC, MAGIC_NUM);
    EEPROM.put(EEPROM_ALARM_SKIP, skipDay);
    EEPROM.commit();
    if (_buzzer) _buzzer->beep(BEEP_BUTTON_FREQ, 50);
  }

  bool loadAlarm(uint8_t &hour12, uint8_t &minute, bool &am, bool &enabled, uint32_t &skipDay) {
    if (EEPROM.read(EEPROM_ALARM_MAGIC) != MAGIC_NUM) return false;
    hour12  = EEPROM.read(EEPROM_ALARM_HOUR);
    minute  = EEPROM.read(EEPROM_ALARM_MINUTE);
    am      = EEPROM.read(EEPROM_ALARM_AM) == 1;
    enabled = EEPROM.read(EEPROM_ALARM_ENABLED) == 1;
    EEPROM.get(EEPROM_ALARM_SKIP, skipDay);
    if (hour12 < 1 || hour12 > 12) hour12 = 12;
    if (minute > 59) minute = 0;
    return true;
  }

  // ---------- Exam ----------
  void saveExam(uint8_t startH, uint8_t startM, uint8_t endH, uint8_t endM, bool enabled, bool started) {
    EEPROM.write(EEPROM_EXAM_START_H, startH);
    EEPROM.write(EEPROM_EXAM_START_M, startM);
    EEPROM.write(EEPROM_EXAM_END_H, endH);
    EEPROM.write(EEPROM_EXAM_END_M, endM);
    EEPROM.write(EEPROM_EXAM_ENABLED, enabled ? 1 : 0);
    EEPROM.write(EEPROM_EXAM_STARTED, started ? 1 : 0);
    EEPROM.write(EEPROM_EXAM_MAGIC, EXAM_MAGIC_NUM);
    EEPROM.commit();
    if (_buzzer) _buzzer->beep(BEEP_BUTTON_FREQ, 50);
  }

  bool loadExam(uint8_t &startH, uint8_t &startM, uint8_t &endH, uint8_t &endM, bool &enabled, bool &started) {
    if (EEPROM.read(EEPROM_EXAM_MAGIC) != EXAM_MAGIC_NUM) return false;
    startH  = EEPROM.read(EEPROM_EXAM_START_H);
    startM  = EEPROM.read(EEPROM_EXAM_START_M);
    endH    = EEPROM.read(EEPROM_EXAM_END_H);
    endM    = EEPROM.read(EEPROM_EXAM_END_M);
    enabled = EEPROM.read(EEPROM_EXAM_ENABLED) == 1;
    started = EEPROM.read(EEPROM_EXAM_STARTED) == 1;
    if (startH > 23) startH = 0;
    if (startM > 59) startM = 0;
    if (endH   > 23) endH   = 0;
    if (endM   > 59) endM   = 0;
    return true;
  }

  void clearExam() {
    EEPROM.write(EEPROM_EXAM_ENABLED, 0);
    EEPROM.write(EEPROM_EXAM_STARTED, 0);
    EEPROM.write(EEPROM_EXAM_MAGIC, 0);
    EEPROM.commit();
  }

  // ---------- Global brightness / speed ----------
  void saveGlobalSettings(uint8_t brightness, uint16_t speed) {
    EEPROM.write(EEPROM_GLOBAL_BRIGHTNESS, brightness);
    EEPROM.put(EEPROM_GLOBAL_SPEED, speed);
    EEPROM.commit();
  }
  void loadGlobalSettings(uint8_t &brightness, uint16_t &speed) {
    brightness = EEPROM.read(EEPROM_GLOBAL_BRIGHTNESS);
    if (brightness > 15) brightness = DAY_BRIGHTNESS;
    EEPROM.get(EEPROM_GLOBAL_SPEED, speed);
    if (speed > 5000 || speed < 10) speed = 100;
  }

  // ---------- Hour format ----------
  void saveHourFormat(bool use12h) {
    EEPROM.write(EEPROM_HOUR_FORMAT, use12h ? 1 : 0);
    EEPROM.commit();
  }
  // returns true if a stored value was found
  bool loadHourFormat(bool &use12h) {
    uint8_t saved = EEPROM.read(EEPROM_HOUR_FORMAT);
    if (saved == 0 || saved == 1) { use12h = (saved == 1); return true; }
    return false;
  }

  // ---------- Clock-off-until ----------
  void saveClockOffUntil(unsigned long until) {
    EEPROM.put(EEPROM_CLOCK_OFF_UNTIL, until);
    EEPROM.commit();
  }
  void loadClockOffUntil(unsigned long &until) {
    EEPROM.get(EEPROM_CLOCK_OFF_UNTIL, until);
  }

  // ---------- Password ----------
  void savePassword(const char* password) {
    int i = 0;
    for (; i <= MAX_PASSWORD_LENGTH; i++) {
      EEPROM.write(EEPROM_PASSWORD + i, password[i]);
      if (password[i] == '\0') break;
    }
    EEPROM.write(EEPROM_PASSWORD_MAGIC, PASSWORD_MAGIC);
    EEPROM.commit();
  }
  bool loadPassword(char* dest, size_t destSize) {
    if (EEPROM.read(EEPROM_PASSWORD_MAGIC) != PASSWORD_MAGIC) return false;
    size_t i = 0;
    for (; i < destSize - 1; i++) {
      dest[i] = EEPROM.read(EEPROM_PASSWORD + i);
      if (dest[i] == '\0') break;
    }
    dest[destSize - 1] = '\0';
    return true;
  }

  // ---------- Last scrolling text (RPT mode source text) ----------
  void saveLastText(const char* text) {
    int addr = EEPROM_LAST_TEXT;
    int len = strlen(text);
    int i = 0;
    for (; i <= len && i < 99; i++) EEPROM.write(addr + i, text[i]);
    EEPROM.commit();
  }
  bool loadLastText(char* dest, size_t destSize) {
    int addr = EEPROM_LAST_TEXT;
    size_t i = 0;
    char c;
    do {
      c = EEPROM.read(addr + i);
      if (c != '\0' && (uint8_t)c != 0xFF && i < destSize - 1) { dest[i] = c; i++; }
    } while (c != '\0' && (uint8_t)c != 0xFF && i < destSize - 1);
    dest[i] = '\0';
    return strlen(dest) > 0;
  }

  // ---------- Per-style / per-textstyle speeds ----------
  void saveStyleSpeed(uint8_t styleIndex, uint16_t speed) {
    if (styleIndex > 20) return;
    EEPROM.put(EEPROM_STYLE_SPEEDS + (styleIndex * 2), speed);
    EEPROM.commit();
  }
  void saveTextStyleSpeed(uint8_t styleIndex, uint16_t speed) {
    if (styleIndex < 1 || styleIndex > 27) return;
    EEPROM.put(EEPROM_TEXTSTYLE_SPEEDS + (styleIndex * 2), speed);
    EEPROM.commit();
  }
  void loadAllSpeeds(uint16_t* styleSpeeds, size_t styleCount,
                     uint16_t* textStyleSpeeds, size_t textStyleCount) {
    for (size_t i = 0; i < styleCount; i++) {
      uint16_t s; EEPROM.get(EEPROM_STYLE_SPEEDS + (i * 2), s);
      if (s >= 10 && s <= 5000) styleSpeeds[i] = s;
    }
    for (size_t i = 1; i < textStyleCount; i++) {
      uint16_t s; EEPROM.get(EEPROM_TEXTSTYLE_SPEEDS + (i * 2), s);
      if (s >= 10 && s <= 2000) textStyleSpeeds[i] = s;
    }
  }

private:
  BuzzerManager* _buzzer = nullptr;
};
