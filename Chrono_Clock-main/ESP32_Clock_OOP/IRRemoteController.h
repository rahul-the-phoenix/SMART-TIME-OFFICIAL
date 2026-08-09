#pragma once
#include <IRremote.hpp>
#include "Config.h"
#include "ClockController.h"

// Translates NEC IR remote codes into ClockController calls. Holds no
// clock state of its own beyond IR debouncing.
class IRRemoteController {
public:
  void begin(ClockController* clock) {
    _clock = clock;
    IrReceiver.begin(IR_RECEIVER_PIN, ENABLE_LED_FEEDBACK);
  }

  void update() {
    if (!IrReceiver.decode()) return;
    unsigned long now_ = millis();
    if (millisDiff(now_, _lastIRTime) > IR_DEBOUNCE) {
      _lastIRTime = now_;
      if (IrReceiver.decodedIRData.address == NEC_ADDRESS)
        handleCommand(IrReceiver.decodedIRData.command);
    }
    IrReceiver.resume();
  }

private:
  static const unsigned long IR_DEBOUNCE = 200UL;
  ClockController* _clock = nullptr;
  unsigned long _lastIRTime = 0;
  uint8_t _powerCycleState = 0;
  bool _buzzerState = true;

  void handleCommand(uint8_t command) {
    switch (command) {
      case IR_POWER_CMD:     powerButton();  break;
      case IR_MODE_CMD:      _clock->modeSelectAction(); break;
      case IR_MUTE_CMD:      muteButton();   break;
      case IR_HOLD_CMD:      _clock->setConfirmAction(); break;
      case IR_PREV_CMD:      prevButton();   break;
      case IR_NEXT_CMD:      nextButton();   break;
      case IR_EQ_CMD:        eqButton();     break;
      case IR_VOL_MINUS_CMD: _clock->adjustBrightness(-1); break;
      case IR_VOL_PLUS_CMD:  _clock->adjustBrightness(+1); break;
      case IR_RPT_CMD:       rptButton();    break;
      case IR_USD_CMD:       usdButton();    break;
      case IR_0_CMD: digit(0); break; case IR_1_CMD: digit(1); break;
      case IR_2_CMD: digit(2); break; case IR_3_CMD: digit(3); break;
      case IR_4_CMD: digit(4); break; case IR_5_CMD: digit(5); break;
      case IR_6_CMD: digit(6); break; case IR_7_CMD: digit(7); break;
      case IR_8_CMD: digit(8); break; case IR_9_CMD: digit(9); break;
      default: break;
    }
  }

  void powerButton() {
    _powerCycleState = (_powerCycleState + 1) % 3;
    _clock->buzzer.beep(BEEP_BUTTON_FREQ, 100);
    auto &st = _clock->state;
    switch (_powerCycleState) {
      case 0:
        st.clockOff = false; st.clockOffUntil = 0;
        st.use12HourFormat = true; _clock->settings.saveHourFormat(true);
        _clock->saveClockOffUntil(); _clock->resetToClockMode();
        break;
      case 1:
        st.use12HourFormat = false; _clock->settings.saveHourFormat(false);
        st.initialDraw = true; st.displayNeedsUpdate = true;
        break;
      case 2:
        st.clockOff = true; st.clockOffUntil = 0;
        _clock->saveClockOffUntil(); _clock->display.clearAll();
        break;
    }
  }

  void muteButton() {
    _buzzerState = !_buzzerState;
    _clock->buzzer.setEnabled(_buzzerState);
    _clock->buzzer.beep(BEEP_BUTTON_FREQ, 100);
  }

  void prevButton() {
    auto &st = _clock->state;
    if (st.styleModeActive) { _clock->adjustSpeed(+1); }
    else if ((st.mode>=3 && st.mode<=8) || (st.mode>=14 && st.mode<=17)) _clock->decrementValue();
  }

  void nextButton() {
    auto &st = _clock->state;
    if (st.styleModeActive) { _clock->adjustSpeed(-1); }
    else if ((st.mode>=3 && st.mode<=8) || (st.mode>=14 && st.mode<=17)) _clock->incrementValue();
  }

  void eqButton() {
    auto &st = _clock->state;
    st.styleModeActive = st.textEffectMode = st.specificAnimationMode = st.daftPunkMode = st.clockMode = false;
    st.mode = 18;
    st.infoModeStartTime = millis(); st.infoDisplayState = 0; st.infoModeNeedsUpdate = true;
    st.initialDraw = true; st.displayNeedsUpdate = true;
    _clock->display.clear(); _clock->display.graphic()->clear();
    _clock->buzzer.beep(2700, 100);
  }

  void rptButton() {
    auto &st = _clock->state;
    _clock->buzzer.beep(BEEP_BUTTON_FREQ, 50);
    if (!st.rptModeActive) { st.rptModeActive = true; st.sequenceIndex = 0; }
    else {
      st.sequenceIndex++;
      if (st.sequenceIndex >= sizeof(st.textStyleSequence)/sizeof(st.textStyleSequence[0])) st.sequenceIndex = 0;
    }
    _clock->activateRPTTextStyle();
  }

  void usdButton() {
    auto &st = _clock->state;
    _clock->buzzer.beep(BEEP_BUTTON_FREQ, 100); delay(100); _clock->buzzer.beep(BEEP_BUTTON_FREQ, 100);
    if (st.rptModeActive) {
      st.rptModeActive = false; st.sequenceIndex = 0;
      st.styleModeActive = st.textEffectMode = st.specificAnimationMode = false;
      st.daftPunkMode = st.clockMode = st.lcdStaticMode = false;
      st.mode = 0; st.initialDraw = true; st.displayNeedsUpdate = true;
      _clock->display.clear(); _clock->display.graphic()->clear(); _clock->display.reset();
      _clock->updateTimeWithPreciseBeep(); _clock->updateDisplayedClockTime();
    } else {
      _clock->discardAction();
    }
  }

  void digit(uint8_t d) {
    auto &st = _clock->state;
    bool inSettingMode = (st.mode>=3 && st.mode<=8) || (st.mode>=14 && st.mode<=17);
    if (inSettingMode) {
      if (millisDiff(millis(), st.lastDigitTime) > DIGIT_TIMEOUT) { st.bufferIndex = 0; st.digitBuffer[0]=0; st.digitBuffer[1]=0; }
      st.lastDigitTime = millis();
      if (st.bufferIndex < 2) {
        st.digitBuffer[st.bufferIndex++] = '0' + d;
        _clock->buzzer.beep(BEEP_BUTTON_FREQ, 30);
        _clock->showDigitBuffer();
      }
      if (st.bufferIndex == 2) { delay(50); _clock->processDigitBuffer(); }
    } else {
      if (st.styleModeActive) _clock->animation.resetMatrix();
      switch (d) {
        case 0: _clock->activateAnimation(10, "Sinewave");     break;
        case 1: _clock->activateAnimation(11, "Wiper");        break;
        case 2: _clock->activateAnimation(2,  "Spectrum 1");   break;
        case 3: _clock->activateAnimation(3,  "Spectrum 2");   break;
        case 4: _clock->activateAnimation(4,  "Hearts");       break;
        case 5: _clock->activateAnimation(13, "Pacman");       break;
        case 6: _clock->activateAnimation(18, "Space Invader");break;
        case 7: _clock->activateAnimation(20, "Eyes");         break;
        case 8: _clock->activateAnimation(8,  "Midline 2");    break;
        case 9: _clock->activateAnimation(9,  "Heartbeat");    break;
      }
    }
  }
};
