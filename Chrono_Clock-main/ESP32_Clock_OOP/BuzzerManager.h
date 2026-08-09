#pragma once
#include <Arduino.h>
#include "Config.h"

// Owns every buzzer/tone interaction. Centralising this removes the risk
// (present in the original code) of some code paths calling tone()/noTone()
// directly and getting out of sync with the beepActive/continuousBeep state.
class BuzzerManager {
public:
  void begin(uint8_t pin) {
    _pin = pin;
    pinMode(_pin, OUTPUT);
  }

  void setEnabled(bool enabled) {
    _enabled = enabled;
    if (!_enabled) stop();
  }
  bool isEnabled() const { return _enabled; }

  void beep(uint16_t freq, uint16_t durationMs) {
    if (!_enabled) return;
    tone(_pin, freq, durationMs);
    _startTime = millis();
    _duration  = durationMs;
    _active    = true;
    _continuous = false;
  }

  void longBeep(uint16_t freq) {
    if (!_enabled) return;
    tone(_pin, freq);
    _startTime  = millis();
    _active     = true;
    _continuous = true;
    _duration   = 0;
  }

  void stop() {
    noTone(_pin);
    _active     = false;
    _continuous = false;
  }

  // Call every loop() iteration; turns off a timed (non-continuous) beep
  // once its duration has elapsed.
  void update() {
    if (_active && !_continuous && _duration > 0 &&
        millisDiff(millis(), _startTime) >= _duration) {
      stop();
    }
  }

  bool isActive() const { return _active; }

private:
  uint8_t       _pin        = BUZZER_PIN;
  bool          _enabled    = true;
  bool          _active     = false;
  bool          _continuous = false;
  uint16_t      _duration   = 0;
  unsigned long _startTime  = 0;
};
