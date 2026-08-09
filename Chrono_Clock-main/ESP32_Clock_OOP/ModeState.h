#pragma once
#include <Arduino.h>
#include "Config.h"

// Shared "what is the display currently doing" state. This used to be a
// dozen loose globals (mode, styleModeActive, textEffectMode, ...); keeping
// them grouped in one small struct makes it obvious which pieces of state
// travel together, while still letting each subsystem (IR, Bluetooth, main
// loop) read/write them directly like before.
struct ModeState {
  uint8_t mode = 0; // 0=clock,1..8 alarm/timer setup,9 timer running,10 alarm ring,
                     // 11 timer over,13..17 exam setup,18 info mode

  bool styleModeActive       = false;
  bool textEffectMode        = false;
  bool specificAnimationMode = false;
  bool daftPunkMode          = false;
  bool clockMode             = false;

  bool initialDraw          = true;
  bool displayNeedsUpdate   = true;
  bool stopwatchInitialDraw = true;

  bool use12HourFormat = true;
  bool colonState      = false;

  bool clockOff = false;
  unsigned long clockOffUntil = 0; // unix time, 0 = indefinite/off-flag only

  uint8_t currentGlobalBrightness = DAY_BRIGHTNESS;

  char curMessage[100] = "Welcome";
  char newMessage[100] = "";
  bool newMessageAvailable = false;
  char lastSavedText[100]  = "";

  uint8_t textStyle       = 1;
  uint8_t currentTextStyle = 0;
  uint8_t specificAnimation = 0;

  bool    rptModeActive = false;
  uint8_t sequenceIndex = 0;
  uint8_t textStyleSequence[9] = {26, 27, 1, 4, 2, 5, 9, 11, 16};

  bool lcdStaticMode = false; // true only while textstyle 26 is active

  // digit-entry buffer used by IR numeric keys while in a settings screen
  char digitBuffer[3] = {0};
  uint8_t bufferIndex = 0;
  unsigned long lastDigitTime = 0;

  // info-mode cycling
  unsigned long infoModeStartTime = 0;
  uint8_t infoDisplayState = 0;
  bool infoModeNeedsUpdate = true;

  // non-blocking "invalid input" flash
  unsigned long errorDisplayStart = 0;
  bool errorDisplayActive = false;
};
