#pragma once
#include "Config.h"
#include "LedMatrixDisplay.h"

// Every full-matrix "graphic" animation (spectrum, hearts, pacman, snake,
// etc.) plus the scrolling-text effect runner and the "Daft Punk" full
// sequence. State that used to live in per-function `static` locals is now
// stored as member fields per-animation, so each animation's state is
// clearly owned and easy to reset from activate()/reset().
class AnimationEngine {
public:
  void begin(LedMatrixDisplay* disp) { _disp = disp; }

  uint16_t globalSpeed = 0;     // 0 = "use style default"
  bool     speedChanged = false;
  unsigned long lastSpeedChange = 0;

  uint16_t styleSpeeds[21] = {
    100, 300, 200, 200, 400, 150, 100, 120, 150, 80,
    120, 50, 100, 100, 80, 100, 200, 100, 150, 200, 300
  };
  uint16_t textStyleSpeeds[28] = {
    0, 0, 100, 100, 100, 100, 100, 100, 100, 100,
    100, 100, 100, 100, 100, 100, 100, 100, 100, 100,
    100, 0, 100, 100, 100, 100, 0, 100
  };

  uint16_t effectiveSpeed(bool textEffectMode, uint8_t currentTextStyle,
                          bool specificAnimationMode, uint8_t specificAnimation,
                          bool daftPunkMode) {
    if (globalSpeed > 0 && globalSpeed <= 5000) return globalSpeed;
    if (textEffectMode && currentTextStyle >= 1 && currentTextStyle <= 27) return textStyleSpeeds[currentTextStyle];
    if (specificAnimationMode && specificAnimation <= 20) return styleSpeeds[specificAnimation];
    if (daftPunkMode) return styleSpeeds[1];
    return styleSpeeds[0];
  }

  void resetMatrix() {
    _disp->clearAll();
  }

  // ---------------- specific single animations ----------------
  // Each returns the (possibly updated) "restart"/init flag, mirroring the
  // original bInit convention: pass true to (re)initialise, get back false
  // once initialised (or true again if the animation wants to loop/restart).
  bool run(uint8_t styleNumber, bool bInit) {
    switch (styleNumber) {
      case 2:  return spectrum1(bInit);
      case 3:  return spectrum2(bInit);
      case 4:  return hearts(bInit);
      case 5:  return fade(bInit);
      case 6:  return scanner(bInit);
      case 7:  return snake(bInit);
      case 8:  return midline2(bInit);
      case 9:  return heartbeat(bInit);
      case 10: return sinewave(bInit);
      case 11: return wiper(bInit);
      case 12: return scanner(bInit);      // "Scanning Bar" reuses scanner
      case 13: return pacman(bInit);
      case 14: return bounceBall(bInit);
      case 15: return arrowScroll(bInit);
      case 16: return arrowRotate(bInit);
      case 17: return scroller(bInit);     // "Scroller Bar"
      case 18: return spaceInvader(bInit);
      case 19: return randomPattern(bInit);
      case 20: return eyes(bInit);
      default: return false;
    }
  }

  bool timeElapsed(uint16_t speed) {
    if (millisDiff(millis(), _prevTimeAnim) < speed) return false;
    _prevTimeAnim = millis();
    return true;
  }

  // ---- Daft Punk combined sequence (text banners + every animation) ----
  const char* daftMessages[6] = { "SCIENCE", "MUSIC", "ELECTRONIC", "ROBOTICS", "FUTURE", "DREAM" };

  void runDaftPunk(MD_Parola &parola) {
    if (millisDiff(millis(), _prevTimeDemo) >= 1000) {
      _prevTimeDemo = millis();
      if (--_timeDemo == 0) { _timeDemo = 6; _changeState = true; }
    }
    uint16_t animSpeed = effectiveSpeed(false, 0, false, 0, true);
    if (_changeState || speedChanged) { _currentState++; _restart = true; _changeState = false; speedChanged = false; }

    switch (_currentState) {
      case 0: case 19: case 20: case 21: case 22: case 23: {
        uint8_t mi = (_currentState == 0) ? 0 : (_currentState - 18);
        if (_restart) {
          parola.displayText(daftMessages[mi], PA_CENTER, animSpeed, 0, PA_SCROLL_LEFT, PA_SCROLL_LEFT);
          _restart = false;
        }
        if (parola.displayAnimate()) { parola.displayReset(); _restart = true; }
        break;
      }
      case 1:  _restart = midline1(_restart);   break;
      case 2:  _restart = midline2(_restart);   break;
      case 3:  _restart = scanner(_restart);    break;
      case 4:  _restart = randomPattern(_restart); break;
      case 5:  _restart = fade(_restart);       break;
      case 6:  _restart = spectrum1(_restart);  break;
      case 7:  _restart = heartbeat(_restart);  break;
      case 8:  _restart = hearts(_restart);     break;
      case 9:  _restart = eyes(_restart);       break;
      case 10: _restart = bounceBall(_restart); break;
      case 11: _restart = arrowScroll(_restart);break;
      case 12: _restart = scroller(_restart);   break;
      case 13: _restart = wiper(_restart);      break;
      case 14: _restart = invaderAnim(_restart);break;
      case 15: _restart = pacman(_restart);     break;
      case 16: _restart = arrowRotate(_restart);break;
      case 17: _restart = spectrum2(_restart);  break;
      case 18: _restart = sinewave(_restart);   break;
      default: _currentState = 0; _restart = true; break;
    }
  }

  void resetDaftPunk() { _currentState = 0; _restart = true; _timeDemo = 6; }

private:
  LedMatrixDisplay* _disp = nullptr;
  unsigned long _prevTimeAnim = 0;
  unsigned long _prevTimeDemo = 0;
  uint8_t  _timeDemo = 6;
  uint8_t  _currentState = 0;
  bool     _restart = true;
  bool     _changeState = false;

  uint16_t curSpeed() {
    return (globalSpeed > 0 && globalSpeed <= 5000) ? globalSpeed : styleSpeeds[1];
  }

  bool midline1(bool bInit) {
    if (bInit) { resetMatrix(); bInit = false; }
    auto g = _disp->graphic();
    g->control(MD_MAX72XX::UPDATE, MD_MAX72XX::OFF);
    for (uint8_t j = 0; j < MAX_DEVICES; j++) { g->setRow(j, 3, 0xff); g->setRow(j, 4, 0xff); }
    g->control(MD_MAX72XX::UPDATE, MD_MAX72XX::ON);
    return bInit;
  }

  bool midline2(bool bInit) {
    static uint8_t idx; static int8_t idOffs;
    if (bInit || speedChanged) { if (bInit) { resetMatrix(); idx = 0; idOffs = 1; } bInit = false; speedChanged = false; }
    if (!timeElapsed(curSpeed())) return bInit;
    auto g = _disp->graphic();
    g->control(MD_MAX72XX::UPDATE, MD_MAX72XX::OFF);
    for (uint8_t j = 0; j < MAX_DEVICES; j++) { g->setRow(j, idx, 0x00); g->setRow(j, 7-idx, 0x00); }
    idx += idOffs;
    if (idx == 0 || idx == 3) idOffs = -idOffs;
    for (uint8_t j = 0; j < MAX_DEVICES; j++) { g->setRow(j, idx, 0xff); g->setRow(j, 7-idx, 0xff); }
    g->control(MD_MAX72XX::UPDATE, MD_MAX72XX::ON);
    return bInit;
  }

  bool scanner(bool bInit) {
    const uint8_t width = 3;
    static uint8_t idx; static int8_t idOffs;
    if (bInit || speedChanged) { if (bInit) { resetMatrix(); idx = 0; idOffs = 1; } bInit = false; speedChanged = false; }
    if (!timeElapsed(curSpeed())) return bInit;
    auto g = _disp->graphic();
    g->control(MD_MAX72XX::UPDATE, MD_MAX72XX::OFF);
    for (uint8_t i = 0; i < width; i++) g->setColumn(idx+i, 0);
    idx += idOffs;
    if (idx == 0 || idx + width == g->getColumnCount()) idOffs = -idOffs;
    for (uint8_t i = 0; i < width; i++) g->setColumn(idx+i, 0xff);
    g->control(MD_MAX72XX::UPDATE, MD_MAX72XX::ON);
    return bInit;
  }

  bool randomPattern(bool bInit) {
    if (bInit || speedChanged) { if (bInit) resetMatrix(); bInit = false; speedChanged = false; }
    if (!timeElapsed(curSpeed())) return bInit;
    auto g = _disp->graphic();
    g->control(MD_MAX72XX::UPDATE, MD_MAX72XX::OFF);
    for (uint8_t i = 0; i < g->getColumnCount(); i++) g->setColumn(i, (uint8_t)random(255));
    g->control(MD_MAX72XX::UPDATE, MD_MAX72XX::ON);
    return bInit;
  }

  bool spectrum1(bool bInit) {
    if (bInit || speedChanged) { if (bInit) resetMatrix(); bInit = false; speedChanged = false; }
    if (!timeElapsed(curSpeed())) return bInit;
    auto g = _disp->graphic();
    g->control(MD_MAX72XX::UPDATE, MD_MAX72XX::OFF);
    for (uint8_t i = 0; i < MAX_DEVICES; i++) {
      uint8_t r = random(8), cd = 0;
      for (uint8_t j = 0; j < r; j++) cd |= (1 << j);
      for (uint8_t j = 1; j < 7; j++) g->setColumn(i, j, ~cd);
    }
    g->control(MD_MAX72XX::UPDATE, MD_MAX72XX::ON);
    return bInit;
  }

  bool spectrum2(bool bInit) {
    if (bInit || speedChanged) { if (bInit) resetMatrix(); bInit = false; speedChanged = false; }
    if (!timeElapsed(curSpeed())) return bInit;
    auto g = _disp->graphic();
    g->control(MD_MAX72XX::UPDATE, MD_MAX72XX::OFF);
    for (uint8_t i = 0; i < g->getColumnCount(); i++) {
      uint8_t r = random(8), cd = 0;
      for (uint8_t j = 0; j < r; j++) cd |= (1 << j);
      g->setColumn(i, ~cd);
    }
    g->control(MD_MAX72XX::UPDATE, MD_MAX72XX::ON);
    return bInit;
  }

  bool heartbeat(bool bInit) {
    const uint8_t BASELINE_ROW = 4;
    static uint8_t state; static uint8_t r, c; static bool bPoint;
    auto g = _disp->graphic();
    if (bInit || speedChanged) {
      if (bInit) { resetMatrix(); state = 0; r = BASELINE_ROW; c = g->getColumnCount()-1; bPoint = true; }
      bInit = false; speedChanged = false;
    }
    if (!timeElapsed(curSpeed())) return bInit;
    g->setPoint(r, c, bPoint);
    switch (state) {
      case 0: if (c == g->getColumnCount()/2+8) state=1; c--; break;
      case 1: if (r!=0) {r--;c--;} else state=2; break;
      case 2: if (r!=7) {r++;c--;} else state=3; break;
      case 3: if (r!=BASELINE_ROW) {r--;c--;} else state=4; break;
      case 4: if (c==0) {c=g->getColumnCount()-1; bPoint=!bPoint; state=0;} else c--; break;
      default: state=0;
    }
    return bInit;
  }

  bool fade(bool bInit) {
    static uint8_t intensity; static int8_t iOffs;
    uint8_t maxBright = 5; // matches original firmware's fixed fallback
    auto g = _disp->graphic();
    if (bInit || speedChanged) {
      if (bInit) {
        resetMatrix(); intensity = 0; iOffs = 1;
        g->control(MD_MAX72XX::INTENSITY, intensity);
        g->control(MD_MAX72XX::UPDATE, MD_MAX72XX::OFF);
        for (uint8_t i = 0; i < g->getColumnCount(); i++) g->setColumn(i, 0xff);
        g->control(MD_MAX72XX::UPDATE, MD_MAX72XX::ON);
      }
      bInit = false; speedChanged = false;
    }
    if (!timeElapsed(curSpeed())) return bInit;
    intensity += iOffs;
    if (intensity == 0 || intensity >= maxBright) iOffs = -iOffs;
    if (intensity > maxBright) intensity = maxBright;
    g->control(MD_MAX72XX::INTENSITY, intensity);
    return bInit;
  }

  bool hearts(bool bInit) {
    const uint8_t NUM_HEARTS = 2;
    const uint8_t heartFull[]  = {0x1c,0x3e,0x7e,0xfc};
    const uint8_t heartEmpty[] = {0x1c,0x22,0x42,0x84};
    const uint8_t dataSize = sizeof(heartFull)/sizeof(heartFull[0]);
    static bool bEmpty;
    auto g = _disp->graphic();
    const uint8_t offset = g->getColumnCount()/(NUM_HEARTS+1);
    if (bInit || speedChanged) { if (bInit) { resetMatrix(); bEmpty = true; } bInit=false; speedChanged=false; }
    if (!timeElapsed(curSpeed())) return bInit;
    g->control(MD_MAX72XX::UPDATE, MD_MAX72XX::OFF);
    for (uint8_t h = 1; h <= NUM_HEARTS; h++) {
      for (uint8_t i = 0; i < dataSize; i++) {
        g->setColumn((h*offset)-dataSize+i,   bEmpty?heartEmpty[i]:heartFull[i]);
        g->setColumn((h*offset)+dataSize-i-1, bEmpty?heartEmpty[i]:heartFull[i]);
      }
    }
    g->control(MD_MAX72XX::UPDATE, MD_MAX72XX::ON);
    bEmpty = !bEmpty;
    return bInit;
  }

  bool bounceBall(bool bInit) {
    static uint8_t idx; static int8_t idOffs;
    auto g = _disp->graphic();
    if (bInit || speedChanged) { if (bInit) { resetMatrix(); idx=0; idOffs=1; } bInit=false; speedChanged=false; }
    if (!timeElapsed(curSpeed())) return bInit;
    g->control(MD_MAX72XX::UPDATE, MD_MAX72XX::OFF);
    g->setColumn(idx, 0); g->setColumn(idx+1, 0);
    idx += idOffs;
    if (idx == 0 || idx == g->getColumnCount()-2) idOffs = -idOffs;
    g->setColumn(idx, 0x18); g->setColumn(idx+1, 0x18);
    g->control(MD_MAX72XX::UPDATE, MD_MAX72XX::ON);
    return bInit;
  }

  bool wiper(bool bInit) {
    static uint8_t idx; static int8_t idOffs;
    auto g = _disp->graphic();
    if (bInit || speedChanged) { if (bInit) { resetMatrix(); idx=0; idOffs=1; } bInit=false; speedChanged=false; }
    if (!timeElapsed(curSpeed())) return bInit;
    g->setColumn(idx, idOffs==1 ? 0xff : 0);
    idx += idOffs;
    if (idx == 0 || idx == g->getColumnCount()) idOffs = -idOffs;
    return bInit;
  }

  bool scroller(bool bInit) {
    const uint8_t width = 3;
    static uint8_t idx;
    auto g = _disp->graphic();
    const uint8_t offset = g->getColumnCount()/3;
    if (bInit || speedChanged) { if (bInit) { resetMatrix(); idx=0; } bInit=false; speedChanged=false; }
    if (!timeElapsed(curSpeed())) return bInit;
    g->control(MD_MAX72XX::UPDATE, MD_MAX72XX::OFF);
    g->transform(MD_MAX72XX::TSL);
    g->setColumn(0, (idx < width) ? 0xff : 0);
    if (++idx == offset) idx = 0;
    g->control(MD_MAX72XX::UPDATE, MD_MAX72XX::ON);
    return bInit;
  }

  bool eyes(bool bInit) {
    const uint8_t NUM_EYES = 2;
    const uint8_t eyeOpen[]  = {0x18,0x3c,0x66,0x66};
    const uint8_t eyeClose[] = {0x18,0x3c,0x3c,0x3c};
    const uint8_t dataSize = sizeof(eyeOpen)/sizeof(eyeOpen[0]);
    auto g = _disp->graphic();
    const uint8_t offset = g->getColumnCount()/(NUM_EYES+1);
    if (bInit || speedChanged) { if (bInit) resetMatrix(); bInit=false; speedChanged=false; }
    if (!timeElapsed(curSpeed())) return bInit;
    bool bOpen = (random(1000) > 100);
    g->control(MD_MAX72XX::UPDATE, MD_MAX72XX::OFF);
    for (uint8_t e = 1; e <= NUM_EYES; e++)
      for (uint8_t i = 0; i < dataSize; i++) {
        g->setColumn((e*offset)-dataSize+i,   bOpen?eyeOpen[i]:eyeClose[i]);
        g->setColumn((e*offset)+dataSize-i-1, bOpen?eyeOpen[i]:eyeClose[i]);
      }
    g->control(MD_MAX72XX::UPDATE, MD_MAX72XX::ON);
    return bInit;
  }

  bool arrowScroll(bool bInit) {
    const uint8_t arrow[] = {0x3c,0x66,0xc3,0x99};
    const uint8_t dataSize = sizeof(arrow)/sizeof(arrow[0]);
    static uint8_t idx;
    auto g = _disp->graphic();
    if (bInit || speedChanged) { if (bInit) { resetMatrix(); idx=0; } bInit=false; speedChanged=false; }
    if (!timeElapsed(curSpeed())) return bInit;
    g->control(MD_MAX72XX::UPDATE, MD_MAX72XX::OFF);
    g->transform(MD_MAX72XX::TSL);
    g->setColumn(0, arrow[idx++]);
    if (idx == dataSize) idx = 0;
    g->control(MD_MAX72XX::UPDATE, MD_MAX72XX::ON);
    return bInit;
  }

  bool invaderAnim(bool bInit) {
    const uint8_t inv1[] = {0x0e,0x98,0x7d,0x36,0x3c};
    const uint8_t inv2[] = {0x70,0x18,0x7d,0xb6,0x3c};
    const uint8_t dataSize = sizeof(inv1)/sizeof(inv1[0]);
    static int8_t idx; static bool iType;
    auto g = _disp->graphic();
    if (bInit || speedChanged) { if (bInit) { resetMatrix(); idx=-dataSize; iType=false; } bInit=false; speedChanged=false; }
    if (!timeElapsed(curSpeed())) return bInit;
    g->control(MD_MAX72XX::UPDATE, MD_MAX72XX::OFF);
    g->clear();
    for (uint8_t i=0; i<dataSize; i++) {
      g->setColumn(idx-dataSize+i,   iType?inv1[i]:inv2[i]);
      g->setColumn(idx+dataSize-i-1, iType?inv1[i]:inv2[i]);
    }
    idx++;
    if (idx == (int8_t)(g->getColumnCount() + dataSize*2)) bInit = true;
    iType = !iType;
    g->control(MD_MAX72XX::UPDATE, MD_MAX72XX::ON);
    return bInit;
  }

  bool spaceInvader(bool bInit) { return invaderAnim(bInit); }

  bool pacman(bool bInit) {
    const uint8_t MAX_FRAMES = 4, PM_DATA_WIDTH = 18;
    static const uint8_t pacmanData[4][18] = {
      {0x3c,0x7e,0x7e,0xff,0xe7,0xc3,0x81,0x00,0x00,0x00,0x00,0xfe,0x7b,0xf3,0x7f,0xfb,0x73,0xfe},
      {0x3c,0x7e,0xff,0xff,0xe7,0xe7,0x42,0x00,0x00,0x00,0x00,0xfe,0x7b,0xf3,0x7f,0xfb,0x73,0xfe},
      {0x3c,0x7e,0xff,0xff,0xff,0xe7,0x66,0x24,0x00,0x00,0x00,0xfe,0x7b,0xf3,0x7f,0xfb,0x73,0xfe},
      {0x3c,0x7e,0xff,0xff,0xff,0xff,0x7e,0x3c,0x00,0x00,0x00,0xfe,0x7b,0xf3,0x7f,0xfb,0x73,0xfe},
    };
    static int16_t idx; static uint8_t frame, deltaFrame;
    auto g = _disp->graphic();
    if (bInit || speedChanged) { if (bInit) { resetMatrix(); idx=-1; frame=0; deltaFrame=1; } bInit=false; speedChanged=false; }
    if (!timeElapsed(curSpeed())) return bInit;
    g->control(MD_MAX72XX::UPDATE, MD_MAX72XX::OFF);
    g->clear();
    for (uint8_t i=0; i<PM_DATA_WIDTH; i++) g->setColumn(idx-PM_DATA_WIDTH+i, 0);
    idx++;
    for (uint8_t i=0; i<PM_DATA_WIDTH; i++) g->setColumn(idx-PM_DATA_WIDTH+i, pacmanData[frame][i]);
    frame += deltaFrame;
    if (frame == 0 || frame == MAX_FRAMES-1) deltaFrame = -deltaFrame;
    if (idx == g->getColumnCount()+PM_DATA_WIDTH) bInit = true;
    g->control(MD_MAX72XX::UPDATE, MD_MAX72XX::ON);
    return bInit;
  }

  bool arrowRotate(bool bInit) {
    static uint16_t idx;
    uint8_t arrow[8] = {0b00000000,0b00011000,0b00111100,0b01111110,0b00011000,0b00011000,0b00011000,0b00000000};
    static const MD_MAX72XX::transformType_t t[] = {
      MD_MAX72XX::TRC, MD_MAX72XX::TRC,
      MD_MAX72XX::TSR,MD_MAX72XX::TSR,MD_MAX72XX::TSR,MD_MAX72XX::TSR,MD_MAX72XX::TSR,MD_MAX72XX::TSR,MD_MAX72XX::TSR,MD_MAX72XX::TSR,
      MD_MAX72XX::TRC, MD_MAX72XX::TRC,
      MD_MAX72XX::TSL,MD_MAX72XX::TSL,MD_MAX72XX::TSL,MD_MAX72XX::TSL,MD_MAX72XX::TSL,MD_MAX72XX::TSL,MD_MAX72XX::TSL,MD_MAX72XX::TSL,
      MD_MAX72XX::TRC,
    };
    auto g = _disp->graphic();
    if (bInit || speedChanged) {
      if (bInit) {
        resetMatrix(); idx = 0;
        g->control(MD_MAX72XX::UPDATE, MD_MAX72XX::OFF);
        for (uint8_t j=0; j<g->getDeviceCount(); j++) g->setBuffer(((j+1)*8)-1, 8, arrow);
        g->control(MD_MAX72XX::UPDATE, MD_MAX72XX::ON);
      }
      bInit=false; speedChanged=false;
    }
    if (!timeElapsed(curSpeed())) return bInit;
    g->control(MD_MAX72XX::WRAPAROUND, MD_MAX72XX::ON);
    g->transform(t[idx++]);
    g->control(MD_MAX72XX::WRAPAROUND, MD_MAX72XX::OFF);
    if (idx == sizeof(t)/sizeof(t[0])) bInit = true;
    return bInit;
  }

  bool sinewave(bool bInit) {
    static uint8_t curWave; static uint8_t idx;
    const uint8_t SW_DATA_WIDTH = 11;
    static const uint8_t waves[3][11] = {
      {9,8,6,1,6,24,96,128,96,16,0},
      {6,12,2,1,2,12,48,64,48,0,0},
      {10,12,2,1,2,12,48,64,128,64,48},
    };
    const uint8_t WAVE_COUNT = 3;
    auto g = _disp->graphic();
    if (bInit || speedChanged) { if (bInit) { resetMatrix(); idx=1; curWave=0; } bInit=false; speedChanged=false; }
    if (!timeElapsed(curSpeed())) return bInit;
    g->control(MD_MAX72XX::WRAPAROUND, MD_MAX72XX::ON);
    g->transform(MD_MAX72XX::TSL);
    g->setColumn(0, waves[curWave][idx++]);
    if (idx > waves[curWave][0]) { curWave = random(WAVE_COUNT); idx = 1; }
    g->control(MD_MAX72XX::WRAPAROUND, MD_MAX72XX::OFF);
    return bInit;
  }

  bool snake(bool bInit) {
    static uint8_t snakeLength; static uint8_t snakePos; static int8_t snakeDir;
    auto g = _disp->graphic();
    if (bInit || speedChanged) { if (bInit) { resetMatrix(); snakeLength=4; snakePos=0; snakeDir=1; } bInit=false; speedChanged=false; }
    if (!timeElapsed(curSpeed())) return bInit;
    g->control(MD_MAX72XX::UPDATE, MD_MAX72XX::OFF);
    g->clear();
    snakePos += snakeDir;
    if (snakePos >= g->getColumnCount()-snakeLength || snakePos == 0) snakeDir = -snakeDir;
    for (uint8_t i=0; i<snakeLength; i++)
      if (snakePos+i < g->getColumnCount())
        for (uint8_t row=1; row<7; row++) g->setPoint(row, snakePos+i, true);
    g->control(MD_MAX72XX::UPDATE, MD_MAX72XX::ON);
    return bInit;
  }
};
