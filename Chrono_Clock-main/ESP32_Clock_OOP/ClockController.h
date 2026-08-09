#pragma once
#include <RTClib.h>
#include "Config.h"
#include "ModeState.h"
#include "BuzzerManager.h"
#include "SettingsStore.h"
#include "LedMatrixDisplay.h"
#include "AnimationEngine.h"
#include "AlarmManager.h"
#include "StopwatchManager.h"
#include "ExamManager.h"

// The "brain" of the clock: owns the shared ModeState plus references to
// every subsystem, and implements every action a button, IR command or
// Bluetooth command can trigger (mode navigation, +/-, discard, animation
// activation, RPT sequence, digit entry, etc). IRRemoteController and
// BluetoothController are thin adapters that translate their respective
// inputs into calls on this class, so the same logic isn't duplicated
// between the two input paths (that duplication was a real risk in the
// original single-file version).
class ClockController {
public:
  ModeState state;
  RTC_DS3231 rtc;
  DateTime   now;

  BuzzerManager   buzzer;
  SettingsStore   settings;
  LedMatrixDisplay display;
  AnimationEngine animation;
  AlarmManager    alarm;
  StopwatchManager stopwatch;
  ExamManager     exam;

  void begin() {
    buzzer.begin(BUZZER_PIN);
    settings.begin(&buzzer);
    alarm.begin(&settings, &buzzer);
    exam.begin(&settings, &buzzer);
    stopwatch.begin(&buzzer);

    settings.loadGlobalSettings(state.currentGlobalBrightness, animation.globalSpeed);
    settings.loadAllSpeeds(animation.styleSpeeds, 21, animation.textStyleSpeeds, 28);
    if (!settings.loadLastText(state.lastSavedText, sizeof(state.lastSavedText)))
      safeStringCopy(state.lastSavedText, "HELLO", sizeof(state.lastSavedText));

   if (!rtc.begin()) {
  while (true) { tone(BUZZER_PIN, 1500, 200); delay(1000); }
}

// ── EOSC ফিক্স: power off অবস্থায়ও oscillator battery দিয়ে চালু রাখা বাধ্যতামূলক করি ──
Wire.beginTransmission(0x68);
Wire.write(0x0E);
Wire.endTransmission(false);
Wire.requestFrom(0x68, 1);
uint8_t controlReg = Wire.read();
if (controlReg & 0x80) {
  Serial.println("EOSC bit was SET — clearing so RTC keeps running on battery.");
  controlReg &= 0x7F;
  Wire.beginTransmission(0x68);
  Wire.write(0x0E);
  Wire.write(controlReg);
  Wire.endTransmission();
}

now = rtc.now();
    now = rtc.now();

    unsigned long clockOffUntil = 0;
    settings.loadClockOffUntil(clockOffUntil);
    state.clockOffUntil = clockOffUntil;
    if (state.clockOffUntil > 0) {
      state.clockOff = (state.clockOffUntil > (unsigned long)now.unixtime());
      if (!state.clockOff) { state.clockOffUntil = 0; settings.saveClockOffUntil(0); }
    }

    bool use12h;
    if (settings.loadHourFormat(use12h)) {
      state.use12HourFormat = use12h;
    } else {
      bool switchState = digitalRead(HOUR_FORMAT_SWITCH_PIN);
      state.use12HourFormat = !switchState;
      settings.saveHourFormat(state.use12HourFormat);
    }

    display.begin();
    display.setIntensity(state.currentGlobalBrightness);
    display.clear();
    animation.begin(&display);

    if (!state.clockOff) { for (int i=0;i<2;i++){ buzzer.beep(BEEP_SECOND_FREQ,100); delay(200);} }

    // Exam startup check (resume mid-window if the board rebooted during one)
    if (exam.enabled) {
      uint32_t currMin  = now.hour()*60 + now.minute();
      uint32_t startMin = exam.startHour*60 + exam.startMin;
      uint32_t endMin   = exam.endHour*60   + exam.endMin;
      bool crossDay = endMin < startMin;
      if (crossDay) { endMin += 1440; if (currMin < (startMin % 1440)) currMin += 1440; }
      if (currMin >= startMin && currMin < endMin) {
        exam.started = true;
        flashBanner("Exam-ON");
      } else if (currMin >= endMin) {
        exam.enabled = exam.started = false;
        exam.save();
      } else {
        exam.started = false;
        flashBanner("Exam-ON");
      }
    }
    if (alarm.enabled && !state.clockOff) flashBanner("Alarm-ON");
  }

  void flashBanner(const char* text) {
    display.parola().setTextAlignment(PA_CENTER);
    display.parola().print(text);
    delay(1000);
    display.clear();
  }

  // ---------------- clock-off ----------------
  void saveClockOffUntil() { settings.saveClockOffUntil(state.clockOffUntil); }

  void checkClockOffTimeout() {
    if (state.clockOff && state.clockOffUntil > 0) {
      if ((unsigned long)now.unixtime() >= state.clockOffUntil) {
        state.clockOff = false; state.clockOffUntil = 0;
        saveClockOffUntil();
        resetToClockMode();
        buzzer.beep(BEEP_BT_COMMAND_FREQ, 100);
      }
    }
  }

  // ---------------- mode reset ----------------
  void resetToClockMode() {
    if (state.clockOff) return;
    state.mode = 0;
    state.initialDraw = true;
    state.displayNeedsUpdate = true;
    state.stopwatchInitialDraw = true;
    state.styleModeActive = state.textEffectMode = state.specificAnimationMode = false;
    state.daftPunkMode = state.clockMode = state.lcdStaticMode = false;
    state.rptModeActive = false;
    state.sequenceIndex = 0;
    display.clear();
    display.reset();
    display.parola().setSpeed(0);
    display.parola().setPause(0);
    display.parola().setTextAlignment(PA_CENTER);
    display.graphic()->clear();
    safeStringCopy(state.curMessage, "Welcome", sizeof(state.curMessage));
    state.textStyle = 1;
    buzzer.stop();
    exam.alertActive = false; exam.alertShown = false;
    stopwatch.running = false; stopwatch.over = false;
    alarm.ringing = false;
  }

  void forceResetToClock() {
    state.mode = 0;
    state.rptModeActive = false; state.sequenceIndex = 0;
    state.styleModeActive = state.textEffectMode = state.specificAnimationMode = false;
    state.daftPunkMode = state.clockMode = state.lcdStaticMode = false;
    state.initialDraw = true; state.displayNeedsUpdate = true; state.stopwatchInitialDraw = true;
    display.clear(); display.graphic()->clear(); display.reset();
    display.parola().setTextAlignment(PA_CENTER);
    display.parola().setSpeed(0); display.parola().setPause(0);
    buzzer.beep(BEEP_BUTTON_FREQ, 100); delay(100); buzzer.beep(BEEP_BUTTON_FREQ, 100);
  }

  // ---------------- time / display ----------------
  void updateTimeWithPreciseBeep() {
    static uint8_t lastRTCSecond = 255;
    static uint8_t lastBrightnessHour = 255;
    static bool lastSwitchState = HIGH, lastStableState = HIGH;
    static unsigned long lastDebounceTime = 0, lastSaveTime = 0;
    static bool formatChanged = false;

    now = rtc.now();
    uint8_t currentSecond = now.second();
    uint8_t currentHour   = now.hour();

    bool currentSwitchState = digitalRead(HOUR_FORMAT_SWITCH_PIN);
    if (currentSwitchState != lastStableState) lastDebounceTime = millis();
    if (millisDiff(millis(), lastDebounceTime) > 50) {
      if (currentSwitchState != lastSwitchState) {
        lastSwitchState = currentSwitchState;
        state.use12HourFormat = !currentSwitchState;
        state.initialDraw = true; state.displayNeedsUpdate = true;
        formatChanged = true; lastSaveTime = millis();
        buzzer.beep(BEEP_BUTTON_FREQ, 100);
      }
    }
    lastStableState = currentSwitchState;

    if (formatChanged && millisDiff(millis(), lastSaveTime) > 2000) {
      settings.saveHourFormat(state.use12HourFormat);
      formatChanged = false;
    }

    if (currentSecond != lastRTCSecond) {
      lastRTCSecond = currentSecond;
      state.colonState = !state.colonState;
      static uint8_t lastSecondBeeped = 255;
      if (state.mode == 0 && !exam.enabled && !state.styleModeActive && !state.clockOff &&
          isBeepSwitchOn() && currentSecond != lastSecondBeeped) {
        lastSecondBeeped = currentSecond;
        bool night = (currentHour >= 21 || currentHour < 6);
        buzzer.beep(night ? BEEP_NIGHT_FREQ : BEEP_SECOND_FREQ, night ? 30 : 60);
      }
      readTemperature();
    }

    if (currentHour != lastBrightnessHour) {
      lastBrightnessHour = currentHour;
      display.setIntensity((currentHour >= 6 && currentHour < 21) ? state.currentGlobalBrightness : NIGHT_BRIGHTNESS);
    }
  }

  bool isBeepSwitchOn() { return digitalRead(BEEP_SWITCH_PIN) == LOW; }

  void readTemperature() {
    if (millisDiff(millis(), _lastTempRead) >= 30000UL) {
      _lastTempRead = millis();
      temperature = (int8_t)rtc.getTemperature();
    }
  }
  int8_t temperature = 0;

  void updateDisplayedClockTime() {
    uint8_t hour12 = now.hour() % 12; if (hour12 == 0) hour12 = 12;
    uint8_t hour24 = now.hour();
    uint8_t minute = now.minute();
    uint8_t second = now.second();
    uint8_t dispHour = state.use12HourFormat ? hour12 : hour24;

    if (state.initialDraw) {
      display.drawCustomTime(dispHour, minute, second, state.colonState);
      _dHour = dispHour; _dMin = minute; _dSec = second;
      state.initialDraw = false;
      return;
    }
    display.drawColon(C1_POS, state.colonState);
    display.drawColon(C2_POS, state.colonState);
    if (second != _dSec) { display.drawDigit(second%10, S2_POS); if (second/10 != _dSec/10) display.drawDigit(second/10, S1_POS); _dSec = second; }
    if (minute != _dMin) { display.drawDigit(minute%10, M2_POS); if (minute/10 != _dMin/10) display.drawDigit(minute/10, M1_POS); _dMin = minute; }
    if (dispHour != _dHour) { display.drawDigit(dispHour%10, H2_POS); if (dispHour/10 != _dHour/10) display.drawDigit(dispHour/10, H1_POS); _dHour = dispHour; }
  }

  void updateDisplayedStopwatchTime(uint8_t h, uint8_t m, uint8_t s) {
    if (state.stopwatchInitialDraw) {
      display.drawCustomTime(h, m, s, state.colonState);
      _swH = h; _swM = m; _swS = s;
      state.stopwatchInitialDraw = false;
      return;
    }
    display.drawColon(C1_POS, state.colonState);
    display.drawColon(C2_POS, state.colonState);
    if (s != _swS) { display.drawDigit(s%10, S2_POS); if (s/10 != _swS/10) display.drawDigit(s/10, S1_POS); _swS = s; }
    if (m != _swM) { display.drawDigit(m%10, M2_POS); if (m/10 != _swM/10) display.drawDigit(m/10, M1_POS); _swM = m; }
    if (h != _swH) { display.drawDigit(h%10, H2_POS); if (h/10 != _swH/10) display.drawDigit(h/10, H1_POS); _swH = h; }
  }

  void updateInfoModeDisplay() {
    if (state.infoModeNeedsUpdate) {
      state.infoModeNeedsUpdate = false;
      display.graphic()->clear();
      uint8_t h = now.hour();
      switch (state.infoDisplayState) {
        case 0: display.drawDate(now.day(), now.month(), now.year()); break;
        case 1: { uint8_t hr12=now.hour()%12; if(hr12==0)hr12=12; display.drawTimeWithAMPM(hr12, now.minute(), now.hour()>=12, state.colonState); break; }
        case 2: display.drawDay(now.dayOfTheWeek()); break;
        case 3: {
          int8_t t = temperature;
          if      (h>=9 && h<12) t += 2;
          else if (h>=12 && h<17) t += 3;
          else if (h>=17 && h<21) t -= 2;
          else if (h>=21) t -= 3;
          else if (h<5) t -= 5;
          if (t < -40) t = -40; if (t > 80) t = 80;
          display.drawTemperature(t);
          break;
        }
      }
    }
    if (millisDiff(millis(), state.infoModeStartTime) >= DISPLAY_CYCLE_INTERVAL) {
      state.infoModeStartTime = millis();
      state.infoDisplayState = (state.infoDisplayState + 1) % 4;
      state.infoModeNeedsUpdate = true;
    }
  }

  void updateTimeOverDisplay() {
    display.clear();
    display.parola().setTextAlignment(PA_CENTER);
    char buf[16];
    snprintf(buf, sizeof(buf), state.colonState ? "TIME UP" : " ");
    display.parola().print(buf);
  }

  void updateTextDisplay() {
    if (state.displayNeedsUpdate || state.initialDraw) { display.clear(); display.graphic()->clear(); }
    display.parola().setTextAlignment(PA_CENTER);
    char buf[20];
    switch (state.mode) {
      case 1:  snprintf(buf,20,alarm.enabled?"Alarm-ON":" Alarm ");  display.parola().print(buf); break;
      case 2:  snprintf(buf,20,"Timer");    display.parola().print(buf); break;
      case 3:  snprintf(buf,20,"Hour: %02d", alarm.hour12);   display.parola().print(buf); break;
      case 4:  snprintf(buf,20,"Min: %02d",  alarm.minute);   display.parola().print(buf); break;
      case 5:  snprintf(buf,20,"%s", alarm.am ? "AM" : "PM"); display.parola().print(buf); break;
      case 6:  snprintf(buf,20,"Hour: %02d", stopwatch.hours);   display.parola().print(buf); break;
      case 7:  snprintf(buf,20,"Min: %02d",  stopwatch.minutes); display.parola().print(buf); break;
      case 8:  if (!stopwatch.running) { snprintf(buf,20,"Sec: %02d", stopwatch.seconds); display.parola().print(buf); } break;
      case 13: snprintf(buf,20,exam.enabled?"Exam-ON":" Exam ");  display.parola().print(buf); break;
      case 14: snprintf(buf,20,"Srt-H: %02d", exam.startHour); display.parola().print(buf); break;
      case 15: snprintf(buf,20,"Srt-M: %02d", exam.startMin);  display.parola().print(buf); break;
      case 16: snprintf(buf,20,"End-H: %02d", exam.endHour);   display.parola().print(buf); break;
      case 17: snprintf(buf,20,"End-M: %02d", exam.endMin);    display.parola().print(buf); break;
      case 18: snprintf(buf,20,"Info Mode"); display.parola().print(buf); break;
      default: break;
    }
    state.displayNeedsUpdate = false;
    state.initialDraw = false;
  }

  // ---------------- alarm / stopwatch / exam ticking ----------------
  void checkAlarm() {
    if (alarm.checkTrigger(now, exam.enabled, state.styleModeActive, state.clockOff)) {
      _alarmTimerStart = millis();
      state.mode = 10;
      state.displayNeedsUpdate = true; state.initialDraw = true;
      buzzer.longBeep(BEEP_ALARM_FREQ);
    }
  }

  void updateStopwatch() {
    if (!stopwatch.running || state.clockOff) return;
    bool justFinished = stopwatch.update();
    if (!stopwatch.running && justFinished) {
      _alarmTimerStart = millis();
      state.mode = 11; state.displayNeedsUpdate = true; state.initialDraw = true;
      state.stopwatchInitialDraw = true;
    } else if (stopwatch.running) {
      updateDisplayedStopwatchTime(stopwatch.remHours, stopwatch.remMinutes, stopwatch.remSeconds);
      if (isBeepSwitchOn()) {
        static uint8_t lastSwSec = 255;
        if (stopwatch.remSeconds != lastSwSec) { lastSwSec = stopwatch.remSeconds; buzzer.beep(BEEP_SECOND_FREQ, 60); }
      }
    }
  }

  void handleTimeOverTimeout() {
    if ((state.mode == 10 || state.mode == 11) && millisDiff(millis(), _alarmTimerStart) > 180000UL) {
      buzzer.stop();
      if (state.mode == 10) alarm.ringing = false; else stopwatch.over = false;
      state.mode = 0; state.initialDraw = true; state.displayNeedsUpdate = true;
    }
  }

  // ---------------- physical button actions ----------------
  void modeSelectAction() {
    if (state.clockOff)   { buzzer.beep(800, 100); return; }
    if (exam.enabled)     { buzzer.beep(800, 100); return; }
    if (state.mode == 10 || state.mode == 11) {
      buzzer.stop(); alarm.ringing = false; stopwatch.over = false;
      state.mode = 0; state.initialDraw = true; state.displayNeedsUpdate = true;
      buzzer.beep(BEEP_BUTTON_FREQ, 100); return;
    }
    if (state.styleModeActive) { resetToClockMode(); buzzer.beep(800, 100); return; }

    if      (state.mode == 0)  state.mode = 1;
    else if (state.mode == 1)  state.mode = 2;
    else if (state.mode == 2)  state.mode = 13;
    else if (state.mode == 13) state.mode = 18;
    else                       state.mode = 0;

    if (state.mode == 18) { state.infoModeStartTime = millis(); state.infoDisplayState = 0; state.infoModeNeedsUpdate = true; }
    state.initialDraw = true; state.displayNeedsUpdate = true;
    buzzer.beep(BEEP_BUTTON_FREQ, 100);
  }

  void setConfirmAction() {
    buzzer.beep(BEEP_BUTTON_FREQ, 250);
    state.displayNeedsUpdate = true;
    switch (state.mode) {
      case 1:  state.mode = 3; state.initialDraw = true; break;
      case 2:  state.mode = 6; stopwatch.setDuration(0,0,0); state.initialDraw = true; break;
      case 3:  state.mode = 4; state.initialDraw = true; break;
      case 4:  state.mode = 5; state.initialDraw = true; break;
      case 5:  alarm.enabled = true; alarm.save(); state.mode = 0; state.initialDraw = true; break;
      case 6:  state.mode = 7; state.initialDraw = true; break;
      case 7:  state.mode = 8; state.initialDraw = true; break;
      case 8:
        if (stopwatch.start()) { state.mode = 9; }
        break;
      case 9:
        if (stopwatch.running) { stopwatch.pause(); state.mode = 2; state.initialDraw = true; }
        break;
      case 13: state.mode = 14; state.initialDraw = true; break;
      case 14: state.mode = 15; state.initialDraw = true; break;
      case 15: state.mode = 16; state.initialDraw = true; break;
      case 16: state.mode = 17; state.initialDraw = true; break;
      case 17: exam.enable(); state.mode = 0; state.initialDraw = true; break;
      case 18: state.infoModeStartTime = millis(); state.infoDisplayState = 0; state.infoModeNeedsUpdate = true; state.initialDraw = true; break;
    }
  }

  void discardAction() {
    buzzer.beep(BEEP_BUTTON_FREQ, 100); delay(100); buzzer.beep(BEEP_BUTTON_FREQ, 100);
    state.displayNeedsUpdate = true;
    if (state.rptModeActive) { handleRPTDiscard(); return; }
    if      (state.mode == 10) { buzzer.stop(); alarm.disableAndStop(); state.mode = 0; state.initialDraw = true; }
    else if (state.mode == 11) { buzzer.stop(); stopwatch.over = false; state.mode = 0; state.initialDraw = true; }
    else if (exam.enabled)     { buzzer.stop(); exam.disable(); state.mode = 0; state.initialDraw = true; }
    else if (state.mode == 9 && stopwatch.running) { stopwatch.running = false; buzzer.stop(); resetToClockMode(); }
    else if (state.mode >= 3 && state.mode <= 8)  { state.mode = 0; alarm.enabled = false; alarm.save(); state.initialDraw = true; }
    else if (state.mode >= 14 && state.mode <= 17){ state.mode = 0; exam.enabled = false; exam.save(); state.initialDraw = true; }
    else if (state.mode==1||state.mode==2||state.mode==13||state.mode==18) { state.mode = 0; state.initialDraw = true; }
    else if (state.mode == 0) {
      if (alarm.enabled) { alarm.enabled = false; alarm.save(); }
      stopwatch.running = false; stopwatch.over = false; buzzer.stop(); state.initialDraw = true;
    }
  }

  void incrementValue() {
    buzzer.beep(BEEP_BUTTON_FREQ, 30);
    state.displayNeedsUpdate = true;
    switch (state.mode) {
      case 3:  alarm.hour12  = (alarm.hour12 % 12) + 1;         break;
      case 4:  alarm.minute  = (alarm.minute + 1) % 60;         break;
      case 5:  alarm.am      = !alarm.am;                        break;
      case 6:  stopwatch.hours   = (stopwatch.hours + 1) % 24;   break;
      case 7:  stopwatch.minutes = (stopwatch.minutes + 1) % 60; break;
      case 8:  if (!stopwatch.running) stopwatch.seconds = (stopwatch.seconds + 1) % 60; break;
      case 14: exam.startHour = (exam.startHour + 1) % 24; break;
      case 15: exam.startMin  = (exam.startMin + 1) % 60;  break;
      case 16: exam.endHour   = (exam.endHour + 1) % 24;   break;
      case 17: exam.endMin    = (exam.endMin + 1) % 60;    break;
    }
  }

  void decrementValue() {
    buzzer.beep(BEEP_BUTTON_FREQ, 30);
    state.displayNeedsUpdate = true;
    switch (state.mode) {
      case 3:  alarm.hour12  = (alarm.hour12 == 1) ? 12 : alarm.hour12 - 1; break;
      case 4:  alarm.minute  = (alarm.minute == 0) ? 59 : alarm.minute - 1; break;
      case 5:  alarm.am      = !alarm.am; break;
      case 6:  stopwatch.hours   = (stopwatch.hours == 0)   ? 23 : stopwatch.hours - 1;   break;
      case 7:  stopwatch.minutes = (stopwatch.minutes == 0) ? 59 : stopwatch.minutes - 1; break;
      case 8:  if (!stopwatch.running) stopwatch.seconds = (stopwatch.seconds == 0) ? 59 : stopwatch.seconds - 1; break;
      case 14: exam.startHour = (exam.startHour == 0) ? 23 : exam.startHour - 1; break;
      case 15: exam.startMin  = (exam.startMin == 0)  ? 59 : exam.startMin - 1;  break;
      case 16: exam.endHour   = (exam.endHour == 0)   ? 23 : exam.endHour - 1;   break;
      case 17: exam.endMin    = (exam.endMin == 0)    ? 59 : exam.endMin - 1;    break;
    }
  }

  // ---------------- digit buffer (IR numeric settings entry) ----------------
  // NOTE (bug fix): the original firmware allowed digit-entry to silently
  // overwrite the stopwatch seconds field even while the stopwatch was
  // running (case 8 had no running-guard, unlike increment/decrementValue
  // which did). incrementValue/decrementValue/here all now consistently
  // guard on `!stopwatch.running`.
  void showDigitBuffer() {
    if (state.bufferIndex == 0) return;
    char tempBuffer[3];
    strncpy(tempBuffer, state.digitBuffer, state.bufferIndex);
    tempBuffer[state.bufferIndex] = '\0';
    int currentValue = atoi(tempBuffer);
    char text[20] = "";
    switch (state.mode) {
      case 3:  snprintf(text,sizeof(text),"Hour:%02d", currentValue); break;
      case 4:  snprintf(text,sizeof(text),"Min:%02d",  currentValue); break;
      case 6:  snprintf(text,sizeof(text),"Hour:%02d", currentValue); break;
      case 7:  snprintf(text,sizeof(text),"Min:%02d",  currentValue); break;
      case 8:  snprintf(text,sizeof(text),"Sec:%02d",  currentValue); break;
      case 14: snprintf(text,sizeof(text),"SrtH:%02d", currentValue); break;
      case 15: snprintf(text,sizeof(text),"SrtM:%02d", currentValue); break;
      case 16: snprintf(text,sizeof(text),"EndH:%02d", currentValue); break;
      case 17: snprintf(text,sizeof(text),"EndM:%02d", currentValue); break;
      default: return;
    }
    display.clear(); display.graphic()->clear();
    display.parola().setTextAlignment(PA_CENTER);
    display.parola().print(text);
    display.parola().displayAnimate();
  }

  void processDigitBuffer() {
    if (state.bufferIndex == 0) return;
    int value = atoi(state.digitBuffer);
    bool validInput = false, resetToZero = false;

    switch (state.mode) {
      case 3:  if (value>=1 && value<=12) { alarm.hour12=value; validInput=true; } else { alarm.hour12=12; resetToZero=true; } break;
      case 4:  if (value>=0 && value<=59) { alarm.minute=value; validInput=true; } else { alarm.minute=0; resetToZero=true; } break;
      case 6:  if (value>=0 && value<=23) { stopwatch.hours=value; validInput=true; } else { stopwatch.hours=0; resetToZero=true; } break;
      case 7:  if (value>=0 && value<=59) { stopwatch.minutes=value; validInput=true; } else { stopwatch.minutes=0; resetToZero=true; } break;
      case 8:
        if (stopwatch.running) { resetToZero=true; break; } // bug fix: don't edit seconds while running
        if (value>=0 && value<=59) { stopwatch.seconds=value; validInput=true; } else { stopwatch.seconds=0; resetToZero=true; }
        break;
      case 14: if (value>=0 && value<=23) { exam.startHour=value; validInput=true; } else { exam.startHour=0; resetToZero=true; } break;
      case 15: if (value>=0 && value<=59) { exam.startMin=value; validInput=true; }  else { exam.startMin=0; resetToZero=true; } break;
      case 16: if (value>=0 && value<=23) { exam.endHour=value; validInput=true; }   else { exam.endHour=0; resetToZero=true; } break;
      case 17: if (value>=0 && value<=59) { exam.endMin=value; validInput=true; }    else { exam.endMin=0; resetToZero=true; } break;
    }

    state.bufferIndex = 0; state.digitBuffer[0] = 0; state.digitBuffer[1] = 0;
    state.displayNeedsUpdate = true;
    updateTextDisplay();
    display.parola().displayAnimate();

    if (validInput) buzzer.beep(BEEP_BUTTON_FREQ, 150);
    else if (resetToZero) { buzzer.beep(2700, 300); state.errorDisplayStart = millis(); state.errorDisplayActive = true; }
  }

  // ---------------- animations / styles ----------------
  void activateAnimation(uint8_t styleNumber, const char *name) {
    state.daftPunkMode = false; state.specificAnimationMode = true;
    state.textEffectMode = false; state.clockMode = false;
    state.styleModeActive = true;
    state.specificAnimation = styleNumber;
    _restartAnim = true;
    animation.globalSpeed = 0;
    animation.resetMatrix();
    buzzer.beep(BEEP_BUTTON_FREQ, 100);
    Serial.print(name); Serial.print(" activated. Speed: ");
    Serial.println(animation.styleSpeeds[styleNumber]);
  }

  void activateRPTTextStyle() {
    if (!state.rptModeActive) return;
    uint8_t style = state.textStyleSequence[state.sequenceIndex];
    state.daftPunkMode = false; state.specificAnimationMode = false;
    state.textEffectMode = true; state.clockMode = false;
    state.styleModeActive = true;
    state.currentTextStyle = style;
    state.lcdStaticMode = (style == 26);
    safeStringCopy(state.newMessage, state.lastSavedText, sizeof(state.newMessage));
    if (style == 27) {
      int len = strlen(state.newMessage);
      if (len > 0 && state.newMessage[len-1] != '+' && len < (int)sizeof(state.newMessage)-1) {
        state.newMessage[len] = '+'; state.newMessage[len+1] = '\0';
      }
    }
    state.newMessageAvailable = true;
    display.clear(); display.graphic()->clear(); display.reset();
  }

  void handleRPTDiscard() {
    state.rptModeActive = false; state.sequenceIndex = 0;
    state.styleModeActive = state.textEffectMode = state.specificAnimationMode = false;
    state.daftPunkMode = state.clockMode = state.lcdStaticMode = false;
    state.mode = 0; state.initialDraw = true; state.displayNeedsUpdate = true;
    display.clear(); display.graphic()->clear(); display.reset();
  }

  void adjustBrightness(int8_t delta) {
    int newVal = (int)state.currentGlobalBrightness + delta;
    if (newVal < 0 || newVal > 15) return;
    state.currentGlobalBrightness = newVal;
    display.setIntensity(state.currentGlobalBrightness);
    settings.saveGlobalSettings(state.currentGlobalBrightness, animation.globalSpeed);
    if (state.styleModeActive) state.initialDraw = true;
    buzzer.beep(2700, 50);
  }

  // dir = +1 slower / -1 faster (matches original PREV=slower, NEXT=faster)
  void adjustSpeed(int8_t dir) {
    if (!state.styleModeActive) return;
    if (dir > 0) {
      if (state.textEffectMode) {
        animation.globalSpeed = min((uint16_t)2000, (uint16_t)(animation.globalSpeed + 10));
        settings.saveTextStyleSpeed(state.currentTextStyle, animation.globalSpeed);
      } else if (state.specificAnimationMode || state.daftPunkMode) {
        animation.globalSpeed = min((uint16_t)5000, (uint16_t)(animation.globalSpeed + 10));
        settings.saveStyleSpeed(state.specificAnimation, animation.globalSpeed);
      } else {
        animation.globalSpeed = min((uint16_t)2000, (uint16_t)(animation.globalSpeed + 10));
      }
    } else {
      if (state.textEffectMode) {
        animation.globalSpeed = (animation.globalSpeed > 15) ? animation.globalSpeed - 10 : 10;
        settings.saveTextStyleSpeed(state.currentTextStyle, animation.globalSpeed);
      } else if (state.specificAnimationMode || state.daftPunkMode) {
        animation.globalSpeed = (animation.globalSpeed > 110) ? animation.globalSpeed - 10 : 10;
        settings.saveStyleSpeed(state.specificAnimation, animation.globalSpeed);
      } else {
        animation.globalSpeed = (animation.globalSpeed > 15) ? animation.globalSpeed - 10 : 10;
      }
    }
    animation.speedChanged = true; animation.lastSpeedChange = millis();
    buzzer.beep(BEEP_BUTTON_FREQ, 100);
  }

  bool restartAnim() const { return _restartAnim; }
  void setRestartAnim(bool v) { _restartAnim = v; }

private:
  unsigned long _lastTempRead = 0;
  unsigned long _alarmTimerStart = 0;
  uint8_t _dHour=0,_dMin=0,_dSec=0;
  uint8_t _swH=0,_swM=0,_swS=0;
  bool _restartAnim = true;
};
