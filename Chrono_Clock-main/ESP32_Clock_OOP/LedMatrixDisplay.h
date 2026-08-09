#pragma once
#include <MD_Parola.h>
#include <MD_MAX72XX.h>
#include <SPI.h>
#include "Config.h"
#include "Font.h"

// Wraps MD_Parola/MD_MAX72XX and all the pixel-level drawing helpers
// (digits, letters, colons, dates, temperature, scrolling text) that used
// to be a pile of free functions sharing the global `display` object.
class LedMatrixDisplay {
public:
  LedMatrixDisplay()
  : _display(MD_MAX72XX::FC16_HW, DATA_PIN, CLK_PIN, CS_PIN, MAX_DEVICES) {}

  void begin() {
    _display.begin();
    _display.setSpeed(0);
    _display.setPause(0);
    _display.setTextAlignment(PA_CENTER);
  }

  MD_Parola& parola() { return _display; }

  void setIntensity(uint8_t level) { _display.setIntensity(level); }
  void clear()      { _display.displayClear(); }
  void reset()      { _display.displayReset(); }
  void animateReset() { if (_display.displayAnimate()) _display.displayReset(); }
  bool animate()    { return _display.displayAnimate(); }

  void clearAll() {
    _display.displayClear();
    graphic()->clear();  // FIXED: using -> instead of .
    _display.displayReset();
  }

  MD_MAX72XX* graphic() { return _display.getGraphicObject(); }

  uint8_t mapCol(uint8_t col) const { return (TOTAL_COLS - 1) - col; }

  // ---------- draw primitives ----------
  void drawDigit(uint8_t digit, uint8_t startCol) {
    if (digit > 9) return;
    for (uint8_t row = 0; row < 8; row++) {
      uint8_t rowData = pgm_read_byte(&lcdDigits[digit][row]);
      for (uint8_t col = 0; col < DIGIT_WIDTH; col++) {
        bool pixel = (rowData >> (DIGIT_WIDTH - col)) & 0x01;
        graphic()->setPoint(row, mapCol(startCol + col), pixel);
      }
    }
  }

  void drawLetter(uint8_t letterIndex, uint8_t startCol) {
    if (letterIndex > 52) return;
    for (uint8_t row = 0; row < 8; row++) {
      uint8_t rowData = pgm_read_byte(&lcdAlpha[letterIndex][row]);
      for (uint8_t col = 0; col < LETTER_WIDTH; col++) {
        bool pixel = (rowData >> (LETTER_WIDTH - col)) & 0x01;
        graphic()->setPoint(row, mapCol(startCol + col), pixel);
      }
    }
  }

  void drawSpecial(uint8_t specialIndex, uint8_t startCol) {
    if (specialIndex > 6) return;
    for (uint8_t row = 0; row < 8; row++) {
      uint8_t rowData = pgm_read_byte(&lcdSpecial[specialIndex][row]);
      for (uint8_t col = 0; col < LETTER_WIDTH; col++) {
        bool pixel = (rowData >> (LETTER_WIDTH - col)) & 0x01;
        graphic()->setPoint(row, mapCol(startCol + col), pixel);
      }
    }
  }

  void drawColon(uint8_t col, bool state) {
    graphic()->setPoint(2, mapCol(col), state);
    graphic()->setPoint(5, mapCol(col), state);
  }

  void drawSlash(uint8_t col) {
    graphic()->setPoint(1, mapCol(col), true);
    graphic()->setPoint(2, mapCol(col), true);
    graphic()->setPoint(3, mapCol(col), false);
    graphic()->setPoint(4, mapCol(col), false);
    graphic()->setPoint(5, mapCol(col), true);
    graphic()->setPoint(6, mapCol(col), true);
  }

  // ---------- high level ----------
  void drawCustomTime(uint8_t g1, uint8_t g2, uint8_t g3, bool showColon) {
    graphic()->clear();
    drawDigit(g1 / 10, H1_POS); drawDigit(g1 % 10, H2_POS);
    drawColon(C1_POS, showColon);
    drawDigit(g2 / 10, M1_POS); drawDigit(g2 % 10, M2_POS);
    drawColon(C2_POS, showColon);
    drawDigit(g3 / 10, S1_POS); drawDigit(g3 % 10, S2_POS);
  }

  void drawDate(uint8_t day, uint8_t month, uint16_t year) {
    graphic()->clear();
    uint8_t year2digit = year % 100;
    drawDigit(day / 10, H1_POS);   drawDigit(day % 10, H2_POS);
    drawSlash(C1_POS);
    drawDigit(month / 10, M1_POS); drawDigit(month % 10, M2_POS);
    drawSlash(C2_POS);
    drawDigit(year2digit / 10, S1_POS); drawDigit(year2digit % 10, S2_POS);
  }

  void drawTimeWithAMPM(uint8_t hour12, uint8_t minute, bool isPM, bool colonState) {
    graphic()->clear();
    drawDigit((hour12 >= 10) ? 1 : 0, H1_POS);
    drawDigit(hour12 % 10, H2_POS);
    drawColon(C1_POS, colonState);
    drawDigit(minute / 10, M1_POS);
    drawDigit(minute % 10, M2_POS);
    drawSpecial(1, C2_POS);
    if (isPM) { drawLetter(15, S3_POS); drawLetter(12, S4_POS); }
    else      { drawLetter(0,  S3_POS); drawLetter(12, S4_POS); }
  }

  void drawDay(uint8_t dayOfWeek) {
    graphic()->clear();
    uint8_t l1, l2, l3, l4, l5, l6;
    l1 = l2 = l3 = l4 = l5 = l6 = 52; // blank
    if (dayOfWeek != 4 && dayOfWeek != 6) {
      switch (dayOfWeek) {
        case 0: l1=18;l2=20;l3=13;l4=3;l5=0;l6=24; break;  // SUNDAY
        case 1: l1=12;l2=14;l3=13;l4=3;l5=0;l6=24; break;  // MONDAY
        case 2: l1=26;l2=19;l3=20;l4=4;l5=18;l6=26; break; // TUESDAY
        case 3: l1=22;l2=4; l3=3; l4=13;l5=4;l6=18; break; // WEDNESDAY
        case 5: l1=5; l2=17;l3=8; l4=3;l5=0;l6=24; break;  // FRIDAY
      }
      drawLetter(l1,L1_POS); drawLetter(l2,L2_POS); drawLetter(l3,L3_POS);
      drawLetter(l4,L4_POS); drawLetter(l5,L5_POS); drawLetter(l6,L6_POS);
    } else {
      uint8_t m1, m2, m3, m4, m5;
      m1=m2=m3=m4=m5=52;
      switch (dayOfWeek) {
        case 4: m1=19;m2=7; m3=20;m4=17;m5=18; break; // THURS
        case 6: m1=18;m2=0; m3=19;m4=20;m5=17; break; // SATUR
      }
      drawLetter(m1,L7_POS); drawLetter(m2,L8_POS); drawLetter(m3,L9_POS);
      drawLetter(m4,L10_POS); drawLetter(m5,L11_POS);
    }
  }

  void drawTemperature(int8_t temp) {
    graphic()->clear();
    drawLetter(19, 5);      // T
    drawSpecial(5, 11);     // =
    if (temp >= 10)      { drawDigit(temp / 10, M1_POS); drawDigit(temp % 10, M2_POS); }
    else if (temp >= 0)  { drawSpecial(1, M1_POS); drawDigit(temp, M2_POS); }
    else                 { drawSpecial(0, M1_POS); drawDigit(-temp, M2_POS); }
    drawLetter(2, 33);      // C
  }

  void drawCustomText(const char *text) {
    if (!text) return;
    graphic()->clear();
    uint16_t total_width = 0;
    for (const char *p = text; *p; p++) {
      if (isalnum((unsigned char)*p)) total_width += 7;
      else if (*p == ':' || *p == ' ') total_width += 4;
    }
    if (total_width > 0) total_width -= 1;
    uint8_t start_col = (total_width < TOTAL_COLS) ? (TOTAL_COLS - total_width) / 2 : 0;

    for (const char *p = text; *p && start_col < TOTAL_COLS; p++) {
      if (*p >= '0' && *p <= '9')      { drawDigit(*p - '0', start_col); start_col += 7; }
      else if (*p >= 'A' && *p <= 'Z') { drawLetter(*p - 'A', start_col); start_col += 7; }
      else if (*p >= 'a' && *p <= 'z') { drawLetter(*p - 'a' + 26, start_col); start_col += 7; }
      else if (*p == ':')              { drawColon(start_col + 1, true); start_col += 4; }
      else if (*p == ' ')              { start_col += 4; }
    }
  }

  void drawLCDStaticText(const char *text) {
    if (!text) return;
    graphic()->clear();
    int textLength = strlen(text);
    int totalWidth = textLength * 7;
    int startCol   = (totalWidth < (int)TOTAL_COLS) ? ((int)TOTAL_COLS - totalWidth) / 2 : 0;
    if (startCol < 0) startCol = 0;

    for (int i = 0; i < textLength && startCol < (int)TOTAL_COLS; i++) {
      char c = text[i];
      if (c >= '0' && c <= '9')      { drawDigit(c - '0', startCol);       startCol += 7; }
      else if (c >= 'A' && c <= 'Z') { drawLetter(c - 'A', startCol);      startCol += 7; }
      else if (c >= 'a' && c <= 'z') { drawLetter(c - 'a' + 26, startCol); startCol += 7; }
      else if (c == ' ')             { startCol += 4; }
      else {
        switch (c) {
          case ':': drawColon(startCol + 1, true); startCol += 4; break;
          case '-': drawSpecial(0, startCol);       startCol += 7; break;
          case '=': drawSpecial(5, startCol);       startCol += 7; break;
          default:  startCol += 4; break;
        }
      }
    }
    _display.displayReset();
  }

  void drawLCDScrollingText(const char *text, uint8_t scrollPosition) {
    if (!text) return;
    int textLength = strlen(text);
    int startCol   = (int)TOTAL_COLS - scrollPosition;

    for (int i = 0; i < textLength; i++) {
      char c = text[i];
      int charStartCol = startCol + (i * 7);
      if (charStartCol + 6 >= 0 && charStartCol < (int)TOTAL_COLS) {
        if (c >= '0' && c <= '9')      drawDigit(c - '0', charStartCol);
        else if (c >= 'A' && c <= 'Z') drawLetter(c - 'A', charStartCol);
        else if (c >= 'a' && c <= 'z') drawLetter(c - 'a' + 26, charStartCol);
        else if (c == ' ') clearCols(charStartCol, 7);
        else {
          switch (c) {
            case ':': clearCols(charStartCol, 4); drawColon(charStartCol + 1, true); break;
            case '-': drawSpecial(0, charStartCol); break;
            case '=': drawSpecial(5, charStartCol); break;
            default:  clearCols(charStartCol, 7); break;
          }
        }
      }
      if (i < textLength - 1) {
        int spaceCol = charStartCol + 6;
        if (spaceCol >= 0 && spaceCol < (int)TOTAL_COLS) graphic()->setColumn(mapCol(spaceCol), 0x00);
      }
    }
    int textStartCol = (int)TOTAL_COLS - (int)scrollPosition;
    for (int col = 0; col < textStartCol; col++)
      if (col >= 0 && col < (int)TOTAL_COLS) graphic()->setColumn(mapCol(col), 0x00);
    int textEndCol = textStartCol + (textLength * 7);
    for (int col = textEndCol; col < (int)TOTAL_COLS; col++)
      if (col >= 0 && col < (int)TOTAL_COLS) graphic()->setColumn(mapCol(col), 0x00);
  }

private:
  void clearCols(int startCol, int width) {
    for (uint8_t row = 0; row < 8; row++)
      for (int col = 0; col < width; col++)
        graphic()->setPoint(row, mapCol(startCol + col), false);
  }

  MD_Parola _display;
};