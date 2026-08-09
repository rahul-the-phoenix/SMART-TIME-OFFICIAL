#pragma once
#include <Arduino.h>

// Custom pixel font used by LedMatrixDisplay. Kept as plain PROGMEM data
// tables (no behaviour here), same bitmaps as the original firmware.
extern const uint8_t PROGMEM lcdDigits[10][8];
extern const uint8_t PROGMEM lcdAlpha[53][8];
extern const uint8_t PROGMEM lcdSpecial[7][8];
