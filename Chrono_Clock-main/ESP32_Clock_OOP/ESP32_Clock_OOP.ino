// =============================================================================
// ESP32 LED Matrix Clock — Object-Oriented rewrite
//
// This is a refactor of the original single-file sketch into classes, one
// per responsibility (BuzzerManager, SettingsStore/EEPROM, LedMatrixDisplay,
// AnimationEngine, AlarmManager, StopwatchManager, ExamManager,
// PasswordManager, IRRemoteController, BluetoothController, and the
// ClockController that ties them together). See Config.h for the EEPROM
// memory map.
//
// BUGS FOUND & FIXED (originally present in the single-file version):
//  1. EEPROM address overlap (critical / silent data corruption):
//     EEPROM_LAST_TEXT (200, up to 99 bytes -> 200-298) overlapped
//     EEPROM_TEXTSTYLE_SPEEDS (256, up to 56 bytes -> 256-311). Saving a
//     long scrolling message corrupted the saved per-textstyle animation
//     speeds, and vice versa. Fixed with a redesigned, non-overlapping
//     EEPROM map in Config.h.
//  2. Digit-entry (IR numeric keys) could silently overwrite the
//     stopwatch's "seconds" field while the stopwatch was actively
//     running (increment/decrement already guarded this, digit-entry did
//     not). Fixed: `processDigitBuffer()` case 8 now also checks
//     `stopwatch.running`.
//  3. Dead/duplicated logic: `lcdStaticMode` was set in several places but
//     never actually read by the display-routing code (which checked
//     `currentTextStyle == 26` directly instead), and the LCD-static
//     drawing code was duplicated between the text-effect runner and the
//     main loop. Consolidated into one path.
// =============================================================================

#include <Wire.h>
#include "Config.h"
#include "ModeState.h"
#include "ClockController.h"
#include "IRRemoteController.h"
#include "BluetoothController.h"

ClockController      clock_;
IRRemoteController   irRemote;
BluetoothController  bluetooth;

// ---------------- physical button debouncing ----------------
void handleButton(uint8_t pin, void (*action)(), unsigned long *lastPress) {
  if (!digitalRead(pin)) {
    if (millisDiff(millis(), *lastPress) > 200) {
      *lastPress = millis();
      action();
    }
    while (!digitalRead(pin)) delay(10);
  }
}

void modeSelectActionWrapper() { clock_.modeSelectAction(); }
void setConfirmActionWrapper() { clock_.setConfirmAction(); }
void discardActionWrapper()    { clock_.discardAction(); }

void handleButtons() {
  static unsigned long lastMode = 0, lastConfirm = 0, lastDiscard = 0;
  handleButton(MODE_SELECT_PIN, modeSelectActionWrapper, &lastMode);
  handleButton(SET_CONFIRM_PIN, setConfirmActionWrapper, &lastConfirm);
  handleButton(DISCARD_PIN,     discardActionWrapper,    &lastDiscard);

  static unsigned long increaseStart = 0, decreaseStart = 0;
  static bool increaseLong = false, decreaseLong = false;
  static unsigned long lastAutoInc = 0, lastAutoDec = 0;

  if (!digitalRead(INCREASE_PIN)) {
    if (!increaseStart) increaseStart = millis();
    if (!increaseLong && millisDiff(millis(), increaseStart) > 1000) { increaseLong = true; clock_.buzzer.beep(BEEP_BUTTON_FREQ, 100); }
    if (increaseLong && millisDiff(millis(), lastAutoInc) > 200) { lastAutoInc = millis(); clock_.incrementValue(); }
  } else {
    if (increaseStart > 0 && !increaseLong) clock_.incrementValue();
    increaseStart = 0; increaseLong = false;
  }

  if (!digitalRead(DECREASE_PIN)) {
    if (!decreaseStart) decreaseStart = millis();
    if (!decreaseLong && millisDiff(millis(), decreaseStart) > 1000) { decreaseLong = true; clock_.buzzer.beep(BEEP_BUTTON_FREQ, 100); }
    if (decreaseLong && millisDiff(millis(), lastAutoDec) > 200) { lastAutoDec = millis(); clock_.decrementValue(); }
  } else {
    if (decreaseStart > 0 && !decreaseLong) clock_.decrementValue();
    decreaseStart = 0; decreaseLong = false;
  }
}

// ---------------- text-effect (scrolling / transition) runner ----------------
void runTextEffect() {
  auto &st = clock_.state;
  auto &an = clock_.animation;
  auto &p  = clock_.display.parola();

  if (an.speedChanged && millisDiff(millis(), an.lastSpeedChange) > 100) {
    p.displayReset();
    safeStringCopy(st.curMessage, st.newMessage, sizeof(st.curMessage));
    st.newMessageAvailable = true;
    an.speedChanged = false;
  }
  if (st.newMessageAvailable) {
    p.displayReset();
    safeStringCopy(st.curMessage, st.newMessage, sizeof(st.curMessage));
    st.newMessageAvailable = false;
    uint16_t es = an.effectiveSpeed(true, st.currentTextStyle, false, 0, false);
    switch (st.currentTextStyle) {
      case 1:  p.displayText(st.curMessage, PA_CENTER, 0,  0, PA_PRINT,          PA_NO_EFFECT);      break;
      case 2:  p.displayText(st.curMessage, PA_CENTER, es, 0, PA_OPENING,        PA_CLOSING);         break;
      case 3:  p.displayText(st.curMessage, PA_CENTER, es, 2000, PA_CLOSING,     PA_OPENING);         break;
      case 4:  p.displayText(st.curMessage, PA_LEFT,   es, 0, PA_SCROLL_LEFT,    PA_SCROLL_LEFT);     break;
      case 5:  p.displayText(st.curMessage, PA_RIGHT,  es, 0, PA_SCROLL_RIGHT,   PA_SCROLL_RIGHT);    break;
      case 6:  p.displayText(st.curMessage, PA_CENTER, es, 0, PA_SCROLL_UP,      PA_SCROLL_UP);       break;
      case 7:  p.displayText(st.curMessage, PA_CENTER, es, 0, PA_SCROLL_DOWN,    PA_SCROLL_DOWN);     break;
      case 8:  p.displayText(st.curMessage, PA_CENTER, es, 0, PA_WIPE,           PA_WIPE);            break;
      case 9:  p.displayText(st.curMessage, PA_CENTER, es, 0, PA_WIPE_CURSOR,    PA_WIPE_CURSOR);     break;
      case 10: p.displayText(st.curMessage, PA_CENTER, es, 0, PA_OPENING,        PA_OPENING);         break;
      case 11: p.displayText(st.curMessage, PA_CENTER, es,1000,PA_OPENING_CURSOR,PA_CLOSING_CURSOR);  break;
      case 12: p.displayText(st.curMessage, PA_CENTER, es, 0, PA_SCAN_HORIZ,     PA_SCAN_HORIZ);      break;
      case 13: p.displayText(st.curMessage, PA_CENTER, es, 0, PA_BLINDS,         PA_BLINDS);          break;
      case 14: p.displayText(st.curMessage, PA_CENTER, es, 0, PA_DISSOLVE,       PA_DISSOLVE);        break;
      case 15: p.displayText(st.curMessage, PA_CENTER, es, 0, PA_MESH,           PA_MESH);            break;
      case 16: p.displayText(st.curMessage, PA_CENTER, es, 0, PA_FADE,           PA_FADE);            break;
      case 17: p.displayText(st.curMessage, PA_CENTER, es, 0, PA_SCROLL_UP_LEFT, PA_SCROLL_UP_LEFT);  break;
      case 18: p.displayText(st.curMessage, PA_CENTER, es, 0, PA_SCROLL_UP_RIGHT,PA_SCROLL_UP_RIGHT); break;
      case 19: p.displayText(st.curMessage, PA_CENTER, es, 0, PA_GROW_UP,        PA_GROW_UP);         break;
      case 20: p.displayText(st.curMessage, PA_CENTER, es,2000,PA_GROW_DOWN,     PA_GROW_DOWN);       break;
      case 21: p.displayText(st.curMessage, PA_CENTER, 0,  0, PA_PRINT,          PA_NO_EFFECT);       break;
      case 22: p.displayText(st.curMessage, PA_CENTER, es, 0, PA_SCAN_VERT,      PA_SCAN_VERT);       break;
      case 23: p.displayText(st.curMessage, PA_CENTER, es, 0, PA_SCROLL_LEFT,    PA_SCROLL_RIGHT);    break;
      case 24: p.displayText(st.curMessage, PA_CENTER, es, 0, PA_SCROLL_UP,      PA_SCROLL_DOWN);     break;
      case 25: p.displayText(st.curMessage, PA_CENTER, es, 0, PA_SCROLL_LEFT,    PA_SCROLL_LEFT);     break;
      case 26:
        // LCD-static text: drawn directly, no MD_Parola transition.
        p.displayClear(); clock_.display.graphic()->clear();
        clock_.display.drawLCDStaticText(st.newMessage);
        break;
      case 27:
        // LCD-scrolling text: handled continuously in loop(), not here.
        break;
      default: p.displayText(st.curMessage, PA_CENTER, es, 0, PA_SCROLL_LEFT, PA_SCROLL_LEFT); break;
    }
  }
  if (st.currentTextStyle == 26 || st.currentTextStyle == 27) return;
  clock_.display.animateReset();
}

void scrollText() {
  auto &st = clock_.state;
  auto &an = clock_.animation;
  auto &p  = clock_.display.parola();
  if (an.speedChanged && millisDiff(millis(), an.lastSpeedChange) > 100) {
    p.displayReset(); st.newMessageAvailable = true; an.speedChanged = false;
  }
  if (st.newMessageAvailable) {
    p.displayReset();
    safeStringCopy(st.curMessage, st.newMessage, sizeof(st.curMessage));
    st.newMessageAvailable = false;
    p.displayText(st.curMessage, PA_LEFT, an.effectiveSpeed(false,0,false,0,false), 0, PA_SCROLL_LEFT, PA_SCROLL_LEFT);
  }
  clock_.display.animateReset();
}

void runClockMode() {
  static unsigned long lastSecond = 0;
  if (millisDiff(millis(), lastSecond) >= 100) {
    clock_.updateTimeWithPreciseBeep();
    clock_.updateDisplayedClockTime();
    lastSecond = millis();
  }
}

void runSpecificAnimation() {
  auto &st = clock_.state;
  if (st.specificAnimation >= 2 && st.specificAnimation <= 20) {
    bool r = clock_.restartAnim();
    r = clock_.animation.run(st.specificAnimation, r);
    clock_.setRestartAnim(r);
  } else {
    st.specificAnimationMode = false;
  }
}

// =============================================================================
void setup() {
  Serial.begin(115200);
  Wire.begin();

  pinMode(MODE_SELECT_PIN, INPUT_PULLUP);
  pinMode(SET_CONFIRM_PIN, INPUT_PULLUP);
  pinMode(INCREASE_PIN, INPUT_PULLUP);
  pinMode(DECREASE_PIN, INPUT_PULLUP);
  pinMode(DISCARD_PIN, INPUT_PULLUP);
  pinMode(BEEP_SWITCH_PIN, INPUT_PULLUP);
  pinMode(HOUR_FORMAT_SWITCH_PIN, INPUT_PULLUP);
  pinMode(IR_RECEIVER_PIN, INPUT);

  clock_.begin();
  irRemote.begin(&clock_);
  bluetooth.begin(&clock_, "ESP32Clock_typeB_for_mess");

  Serial.println("=== ESP32 Clock (OOP) Ready ===");
}

void loop() {
  clock_.updateTimeWithPreciseBeep();
  clock_.buzzer.update();
  handleButtons();
  bluetooth.update();
  irRemote.update();
  clock_.checkClockOffTimeout();

  auto &st = clock_.state;

  if (st.bufferIndex > 0 && millisDiff(millis(), st.lastDigitTime) > DIGIT_TIMEOUT)
    clock_.processDigitBuffer();

  if (st.errorDisplayActive && millisDiff(millis(), st.errorDisplayStart) > 1500) {
    st.errorDisplayActive = false;
    st.displayNeedsUpdate = true;
    clock_.updateTextDisplay();
  }

  // LCD scrolling (textstyle 27)
  static uint8_t  lcdScrollPosition = 0;
  static unsigned long lastLCDScroll = 0;
  if (st.styleModeActive && st.textEffectMode && st.currentTextStyle == 27) {
    uint16_t lcdScrollSpeed = constrain(clock_.animation.effectiveSpeed(true, 27, false, 0, false), 10, 5000);
    if (millisDiff(millis(), lastLCDScroll) >= lcdScrollSpeed) {
      lastLCDScroll = millis();
      lcdScrollPosition++;
      int textWidth = strlen(st.newMessage) * 7;
      if ((int)lcdScrollPosition > textWidth + (int)TOTAL_COLS) lcdScrollPosition = 0;
      clock_.display.drawLCDScrollingText(st.newMessage, lcdScrollPosition);
    }
  }

  // Periodic alarm/timer/exam checks (every 50ms)
  static unsigned long lastUpdate = 0;
  if (millisDiff(millis(), lastUpdate) >= 50) {
    lastUpdate = millis();
    if (!st.styleModeActive && !st.clockOff) {
      clock_.checkAlarm();
      if (st.mode == 9 || (st.mode == 0 && clock_.stopwatch.running)) clock_.updateStopwatch();
      clock_.exam.update(clock_.now);
      clock_.exam.updateAlertTimeout();
      clock_.handleTimeOverTimeout();
    }
  }

  // RPT-mode physical buttons
  static unsigned long lastRPTCheck = 0;
  if (millisDiff(millis(), lastRPTCheck) > 100) {
    lastRPTCheck = millis();
    if (st.rptModeActive && digitalRead(SET_CONFIRM_PIN) == LOW) {
      delay(50); while (digitalRead(SET_CONFIRM_PIN) == LOW);
      clock_.activateRPTTextStyle();
      clock_.buzzer.beep(BEEP_BUTTON_FREQ, 30);
    }
    if (st.rptModeActive && digitalRead(DISCARD_PIN) == LOW) {
      delay(50); while (digitalRead(DISCARD_PIN) == LOW);
      st.rptModeActive = false;
      clock_.resetToClockMode();
      clock_.buzzer.beep(BEEP_BUTTON_FREQ, 100);
    }
  }

  // ===== DISPLAY ROUTING =====
  if (st.clockOff) {
    clock_.display.clearAll();
  }
  else if (st.styleModeActive) {
    if      (st.clockMode)                                 runClockMode();
    else if (st.textEffectMode && st.currentTextStyle==27) { /* handled above */ }
    else if (st.textEffectMode && st.currentTextStyle==26) {
      if (st.newMessageAvailable) {
        clock_.display.clear(); clock_.display.graphic()->clear();
        clock_.display.drawLCDStaticText(st.newMessage);
        st.newMessageAvailable = false;
      }
    }
    else if (st.textEffectMode)        runTextEffect();
    else if (st.specificAnimationMode) runSpecificAnimation();
    else if (st.daftPunkMode)          clock_.animation.runDaftPunk(clock_.display.parola());
    else                                scrollText();
  }
  else if (st.mode == 0) {
    if (clock_.exam.alertActive) {
      if (!clock_.exam.alertShown) { clock_.display.drawCustomText(clock_.exam.alertMessage); clock_.exam.alertShown = true; }
    } else {
      if (clock_.exam.alertShown) { st.initialDraw = true; clock_.exam.alertShown = false; }
      clock_.updateDisplayedClockTime();
    }
  }
  else if (st.mode == 9)  { /* updateStopwatch() draws */ }
  else if (st.mode == 10 || st.mode == 11) { clock_.updateTimeOverDisplay(); clock_.display.animate(); }
  else if (st.mode == 18) clock_.updateInfoModeDisplay();
  else {
    if (st.displayNeedsUpdate || st.initialDraw) clock_.updateTextDisplay();
    clock_.display.animate();
  }

  delay(10);
}
