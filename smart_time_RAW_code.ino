#include <MD_Parola.h>
#include <MD_MAX72xx.h>
#include <SPI.h>
#include <Wire.h>
#include "RTClib.h"
#include <EEPROM.h>
#include <BluetoothSerial.h>
// ========== IR REMOTE CONFIGURATION ==========
#include <IRremote.hpp>  // IRremoteESP8266 library

#define IR_RECEIVER_PIN 4

// NEC Protocol Settings
#define NEC_ADDRESS 0x80  // Your remote's fixed address

// Command values from your remote
#define IR_POWER_CMD 0x12      // POWER button (18)
#define IR_MODE_CMD 0x1A       // MODE button (26)  
#define IR_MUTE_CMD 0x1E       // MUTE button (30)
#define IR_HOLD_CMD 0x01       // HOLD button (1)
#define IR_PREV_CMD 0x02       // PREV button (2)
#define IR_NEXT_CMD 0x03       // NEXT button (3)
#define IR_EQ_CMD 0x04         // EQ button (4)
#define IR_VOL_MINUS_CMD 0x05  // VOL- button (5)
#define IR_VOL_PLUS_CMD 0x06   // VOL+ button (6)
#define IR_RPT_CMD 0x08        // RPT button (8)
#define IR_USD_CMD 0x09        // U/SD button (9)
#define IR_0_CMD 0x07          // 0 button (7)
#define IR_1_CMD 0x0A          // 1 button (10)
#define IR_2_CMD 0x1B          // 2 button (27)
#define IR_3_CMD 0x1F          // 3 button (31)
#define IR_4_CMD 0x0C          // 4 button (12)
#define IR_5_CMD 0x0D          // 5 button (13)
#define IR_6_CMD 0x0E          // 6 button (14)
#define IR_7_CMD 0x00          // 7 button (0)
#define IR_8_CMD 0x0F          // 8 button (15)
#define IR_9_CMD 0x19          // 9 button (25)


// IR Variables


// ========== CONFIGURATION START ==========
#define HARDWARE_TYPE MD_MAX72XX::FC16_HW
#define MAX_DEVICES 6
#define CLK_PIN 18
#define DATA_PIN 23
#define CS_PIN 5
#define BUZZER_PIN 19

// Button Pins (ESP32)
#define MODE_SELECT_PIN 32 // Button 1: Mode select
#define SET_CONFIRM_PIN 33 // Button 2: Set/Confirm
#define INCREASE_PIN 25    // Button 3: Increase
#define DECREASE_PIN 26    // Button 4: Decrease
#define DISCARD_PIN 27     // Button 5: Discard/Reset
#define BEEP_SWITCH_PIN 14 // External switch for beep control
#define HOUR_FORMAT_SWITCH_PIN 12
// Buzzer frequencies
#define BEEP_BUTTON_FREQ 1800    // Button beeps
#define BEEP_ALARM_FREQ 2700     // Alarm continuous
#define BEEP_STOPWATCH_FREQ 2700 // Stopwatch continuous
#define BEEP_SECOND_FREQ 2700     // Per second beep - DEFAULT
#define BEEP_NIGHT_FREQ 800      // Night beep - SOFT
#define BEEP_BT_COMMAND_FREQ 2700 // Bluetooth command beep
#define EEPROM_LAST_TEXT 200 

// Brightness settings
#define DAY_BRIGHTNESS 3  // 6:00 AM to 9:00 PM
#define NIGHT_BRIGHTNESS 0 // 9:00 PM to 6:00 AM

// EEPROM Addresses
#define EEPROM_ALARM_HOUR 0    // Alarm hour storage address
#define EEPROM_ALARM_MINUTE 1  // Alarm minute storage address
#define EEPROM_ALARM_AM 2      // Alarm AM/PM storage address
#define EEPROM_ALARM_ENABLED 3 // Alarm enabled status storage address
#define EEPROM_MAGIC_NUMBER 4  // Magic number to check if data is valid
#define EEPROM_EXAM_START_H 10
#define EEPROM_EXAM_START_M 11
#define EEPROM_EXAM_END_H 12
#define EEPROM_EXAM_END_M 13
#define EEPROM_EXAM_ENABLED 14
#define EEPROM_EXAM_STARTED 15
#define EEPROM_EXAM_MAGIC 16
#define EEPROM_ALARM_SKIP 20 // 4 bytes for alarm skip day
#define EEPROM_GLOBAL_BRIGHTNESS 30
#define EEPROM_GLOBAL_SPEED 32 // 2 bytes
#define EEPROM_CLOCK_OFF_UNTIL 40 // 4 bytes for clock off until timestamp
#define EEPROM_PASSWORD 100 // 50 bytes for password storage
#define EEPROM_PASSWORD_MAGIC 150 // 1 byte for password magic number
#define EEPROM_HOUR_FORMAT 50
// Magic numbers to verify EEPROM data
#define MAGIC_NUM 123
#define EXAM_MAGIC_NUM 200
#define PASSWORD_MAGIC 177
// EEPROM Addresses
#define EEPROM_TEXTSTYLE_SPEEDS 200  // 28 * 2 = 56 bytes for textstyle speeds
#define EEPROM_STYLE_SPEEDS 256      // 21 * 2 = 42 bytes for style speeds

// Display cycle timing for INFO mode
#define DISPLAY_CYCLE_INTERVAL 8000 // 8 seconds per display

// Password settings
#define MAX_PASSWORD_LENGTH 20
#define DEFAULT_PASSWORD "admin123@"

// Password change states
enum PasswordChangeState {
  PASSWORD_CHANGE_NONE,
  PASSWORD_CHANGE_REQUESTED,
  PASSWORD_CHANGE_VERIFYING,
  PASSWORD_CHANGE_NEW_PASSWORD,
  PASSWORD_CHANGE_CONFIRM,
  PASSWORD_CHANGE_COMPLETE
};




// ========== STYLE CONFIGURATION ==========
// Default speeds for different effects (in milliseconds)
uint16_t defaultStyleSpeeds[21] = {
  100,  // style(0) - Text scrolling
  300,  // style(1) - Daft Punk Sequence
  200,  // style(2) - Sound Spectrum 1
  200,  // style(3) - Sound Spectrum 2
  400,  // style(4) - Hearts
  150,  // style(5) - Fade
  100,  // style(6) - Scanner
  120,  // style(7) - Snake
  150,  // style(8) - Midline 2
  80,   // style(9) - Heartbeat
  120,  // style(10) - Sinewave
  50,   // style(11) - Wiper
  100,  // style(12) - Scanning Bar
  100,  // style(13) - Pacman
  80,   // style(14) - Bounce Ball
  100,  // style(15) - Arrow Scroll
  200,  // style(16) - Arrow Rotate
  100,  // style(17) - Scroller Bar
  150,  // style(18) - Space Invader
  200,  // style(19) - Random Pattern
  300   // style(20) - Eyes Animation
};

uint16_t defaultTextStyleSpeeds[28] = {
  0,    // index 0 - unused
  0,    // textstyle(1) - Normal Text (No Scroll)
  100,  // textstyle(2) - Open Effect
  100,  // textstyle(3) - Close Effect
  100,  // textstyle(4) - SCROLL_LEFT
  100,  // textstyle(5) - SCROLL_RIGHT
  100,  // textstyle(6) - SCROLL_UP
  100,  // textstyle(7) - SCROLL_DOWN
  100,  // textstyle(8) - WIPE
  100,  // textstyle(9) - WIPE_CURSOR
  100,  // textstyle(10) - OPENING
  100,  // textstyle(11) - OPENING_CURSOR
  100,  // textstyle(12) - SLICE
  100,  // textstyle(13) - BLINDS
  100,  // textstyle(14) - DISSOLVE
  100,  // textstyle(15) - MESH
  100,  // textstyle(16) - FADE
  100,  // textstyle(17) - SCROLL UP LEFT
  100,  // textstyle(18) - SCROLL UP RIGHT
  100,  // textstyle(19) - GROW UP
  100,  // textstyle(20) - GROW DOWN
  0,    // textstyle(21) - PRINT (No animation)
  100,  // textstyle(22) - SCAN VERT
  100,  // textstyle(23) - SCROLL LEFT-RIGHT PING PONG
  100,  // textstyle(24) - SCROLL UP-DOWN PING PONG
  100,  // textstyle(25) - SPRITE EFFECT
  0,    // textstyle(26) - STATIC LCD DIGITS/ALPHABET (NO ANIMATION)
  100   // textstyle(27) - LCD DIGITS/ALPHABET SCROLL LEFT
};

// Graphic animation function pointers
typedef bool (*AnimationFunc)(bool);
AnimationFunc graphicAnimations[21] = {
  NULL, // style(0) - handled separately
  NULL, // style(1) - Daft Punk (special)
  NULL, // style(2) - Sound Spectrum 1
  NULL, // style(3) - Sound Spectrum 2
  NULL, // style(4) - Hearts
  NULL, // style(5) - Fade
  NULL, // style(6) - Scanner
  NULL, // style(7) - Snake
  NULL, // style(8) - Midline 2
  NULL, // style(9) - Heartbeat
  NULL, // style(10) - Sinewave
  NULL, // style(11) - Wiper
  NULL, // style(12) - Scanning Bar
  NULL, // style(13) - Pacman
  NULL, // style(14) - Bounce Ball
  NULL, // style(15) - Arrow Scroll
  NULL, // style(16) - Arrow Rotate
  NULL, // style(17) - Scroller Bar
  NULL, // style(18) - Space Invader
  NULL,  // style(19) - Random Pattern
  NULL  // style(20) - Eyes Animation
};
// ========== END CONFIGURATION ==========

// ========== CUSTOM DIGIT FONT (LCD STYLE) ==========
const uint8_t PROGMEM lcdDigits[10][8] = {
    {0b00111100, 0b01100110, 0b01100110, 0b01100110, 0b01100110, 0b01100110, 0b01100110, 0b00111100},
    {0b00011000, 0b00111000, 0b00011000, 0b00011000, 0b00011000, 0b00011000, 0b00011000, 0b01111110},
    {0b00111100, 0b01100110, 0b00000110, 0b00001100, 0b00011000, 0b00110000, 0b01100000, 0b01111110},
    {0b00111100, 0b01100110, 0b00000110, 0b00011100, 0b00000110, 0b00000110, 0b01100110, 0b00111100},
    {0b00000110, 0b00001110, 0b00011110, 0b00110110, 0b01100110, 0b01111110, 0b00000110, 0b00000110},
    {0b01111110, 0b01100000, 0b01100000, 0b01111100, 0b00000110, 0b00000110, 0b01100110, 0b00111100},
    {0b00111100, 0b01100110, 0b01100000, 0b01111100, 0b01100110, 0b01100110, 0b01100110, 0b00111100},
    {0b01111110, 0b00000110, 0b00001100, 0b00011000, 0b00110000, 0b00110000, 0b00110000, 0b00110000},
    {0b00111100, 0b01100110, 0b01100110, 0b00111100, 0b01100110, 0b01100110, 0b01100110, 0b00111100},
    {0b00111100, 0b01100110, 0b01100110, 0b01100110, 0b00111110, 0b00000110, 0b01100110, 0b00111100}};

// ========== CUSTOM ALPHABET FONT (LCD STYLE) ==========
const uint8_t PROGMEM lcdAlpha[53][8] = {
    {0b00111100, 0b01100110, 0b01100110, 0b01111110, 0b01100110, 0b01100110, 0b01100110, 0b01100110}, // A
    {0b01111100, 0b01100110, 0b01100110, 0b01111100, 0b01100110, 0b01100110, 0b01100110, 0b01111100}, // B
    {0b00111100, 0b01100110, 0b01100000, 0b01100000, 0b01100000, 0b01100000, 0b01100110, 0b00111100}, // C
    {0b01111000, 0b01101100, 0b01100110, 0b01100110, 0b01100110, 0b01100110, 0b01101100, 0b01111000}, // D
    {0b01111110, 0b01100000, 0b01100000, 0b01111100, 0b01100000, 0b01100000, 0b01100000, 0b01111110}, // E
    {0b01111110, 0b01100000, 0b01100000, 0b01111100, 0b01100000, 0b01100000, 0b01100000, 0b01100000}, // F
    {0b00111100, 0b01100110, 0b01100000, 0b01100000, 0b01101110, 0b01100110, 0b01100110, 0b00111100}, // G
    {0b01100110, 0b01100110, 0b01100110, 0b01111110, 0b01100110, 0b01100110, 0b01100110, 0b01100110}, // H
    {0b00111100, 0b00011000, 0b00011000, 0b00011000, 0b00011000, 0b00011000, 0b00011000, 0b00111100}, // I
    {0b00000110, 0b00000110, 0b00000110, 0b00000110, 0b00000110, 0b01100110, 0b01100110, 0b00111100}, // J
    {0b01100110, 0b01101100, 0b01111000, 0b01110000, 0b01111000, 0b01101100, 0b01100110, 0b01100110}, // K
    {0b01100000, 0b01100000, 0b01100000, 0b01100000, 0b01100000, 0b01100000, 0b01100000, 0b01111110}, // L
    {0b11000011, 0b11100111, 0b11111111, 0b11011011, 0b11000011, 0b11000011, 0b11000011, 0b11000011}, // M
    {0b11000011, 0b11100011, 0b11110011, 0b11011011, 0b11001111, 0b11000111, 0b11000011, 0b11000011}, // N
    {0b00111100, 0b01100110, 0b01100110, 0b01100110, 0b01100110, 0b01100110, 0b01100110, 0b00111100}, // O
    {0b01111100, 0b01100110, 0b01100110, 0b01111100, 0b01100000, 0b01100000, 0b01100000, 0b01100000}, // P
    {0b00111100, 0b01100110, 0b01100110, 0b01100110, 0b01100110, 0b01101110, 0b00111100, 0b00000111}, // Q
    {0b01111100, 0b01100110, 0b01100110, 0b01111100, 0b01111000, 0b01101100, 0b01100110, 0b01100110}, // R
    {0b00111100, 0b01100110, 0b01100000, 0b00111100, 0b00000110, 0b00000110, 0b01100110, 0b00111100}, // S
    {0b01111110, 0b00011000, 0b00011000, 0b00011000, 0b00011000, 0b00011000, 0b00011000, 0b00011000}, // T
    {0b01100110, 0b01100110, 0b01100110, 0b01100110, 0b01100110, 0b01100110, 0b01100110, 0b00111100}, // U
    {0b01100110, 0b01100110, 0b01100110, 0b01100110, 0b01100110, 0b01100110, 0b00111100, 0b00011000}, // V
    {0b11000011, 0b11000011, 0b11000011, 0b11000011, 0b11011011, 0b11111111, 0b11100111, 0b11000011}, // W
    {0b01100110, 0b01100110, 0b00111100, 0b00011000, 0b00011000, 0b00111100, 0b01100110, 0b01100110}, // X
    {0b01100110, 0b01100110, 0b01100110, 0b00111100, 0b00011000, 0b00011000, 0b00011000, 0b00011000}, // Y
    {0b01111110, 0b00000110, 0b00001100, 0b00011000, 0b00110000, 0b01100000, 0b01100000, 0b01111110}, // Z
    {0b00000000, 0b00000000, 0b00111100, 0b00000110, 0b00111110, 0b01100110, 0b01100110, 0b00111110}, // a
    {0b01100000, 0b01100000, 0b01111100, 0b01100110, 0b01100110, 0b01100110, 0b01100110, 0b01111100}, // b
    {0b00000000, 0b00000000, 0b00111100, 0b01100110, 0b01100000, 0b01100000, 0b01100110, 0b00111100}, // c
    {0b00000110, 0b00000110, 0b00111110, 0b01100110, 0b01100110, 0b01100110, 0b01100110, 0b00111110}, // d
    {0b00000000, 0b00000000, 0b00111100, 0b01100110, 0b01111110, 0b01100000, 0b01100110, 0b00111100}, // e
    {0b00001100, 0b00011000, 0b00011000, 0b01111110, 0b00011000, 0b00011000, 0b00011000, 0b00011000}, // f
    {0b00000000, 0b00111110, 0b01100110, 0b01100110, 0b00111110, 0b00000110, 0b01100110, 0b00111100}, // g
    {0b01100000, 0b01100000, 0b01111100, 0b01100110, 0b01100110, 0b01100110, 0b01100110, 0b01100110}, // h
    {0b00011000, 0b00000000, 0b00111000, 0b00011000, 0b00011000, 0b00011000, 0b00011000, 0b00111100}, // i
    {0b00001100, 0b00000000, 0b00011100, 0b00001100, 0b00001100, 0b00001100, 0b01101100, 0b00111000}, // j
    {0b01100000, 0b01100000, 0b01100110, 0b01101100, 0b01111000, 0b01101100, 0b01100110, 0b01100110}, // k
    {0b00111000, 0b00011000, 0b00011000, 0b00011000, 0b00011000, 0b00011000, 0b00011000, 0b00111100}, // l
    {0b00000000, 0b00000000, 0b01101011, 0b01111111, 0b01101011, 0b01101011, 0b01101011, 0b01101011}, // m
    {0b00000000, 0b00000000, 0b01111100, 0b01100110, 0b01100110, 0b01100110, 0b01100110, 0b01100110}, // n
    {0b00000000, 0b00000000, 0b00111100, 0b01100110, 0b01100110, 0b01100110, 0b01100110, 0b00111100}, // o
    {0b00000000, 0b01111100, 0b01100110, 0b01100110, 0b01111100, 0b01100000, 0b01100000, 0b01100000}, // p
    {0b00000000, 0b00111110, 0b01100110, 0b01100110, 0b0111110, 0b00000110, 0b00000110, 0b00000110},  // q
    {0b00000000, 0b00000000, 0b01101100, 0b01110110, 0b01100000, 0b01100000, 0b01100000, 0b01100000}, // r
    {0b00000000, 0b00000000, 0b00111100, 0b01100000, 0b00111100, 0b00000110, 0b01100110, 0b00111100}, // s
    {0b00011000, 0b00011000, 0b01111110, 0b00011000, 0b00011000, 0b00011000, 0b00011000, 0b00001100}, // t
    {0b00000000, 0b00000000, 0b01100110, 0b01100110, 0b01100110, 0b01100110, 0b01101110, 0b00111110}, // u
    {0b00000000, 0b00000000, 0b01100110, 0b01100110, 0b01100110, 0b01100110, 0b00111100, 0b00011000}, // v
    {0b00000000, 0b00000000, 0b11000011, 0b11000011, 0b11011011, 0b11111111, 0b01100110, 0b01100110}, // w
    {0b00000000, 0b00000000, 0b01100110, 0b00111100, 0b00011000, 0b00111100, 0b01100110, 0b01100110}, // x
    {0b00000000, 0b01100110, 0b01100110, 0b01100110, 0b00111110, 0b00000110, 0b01100110, 0b00111100}, // y
    {0b00000000, 0b00000000, 0b01111110, 0b00001100, 0b00011000, 0b00110000, 0b01100000, 0b01111110}, // z
    {0b00000000, 0b00000000, 0b00000000, 0b00000000, 0b00000000, 0b00000000, 0b00000000, 0b00000000}  // blank
};

// Special characters
const uint8_t PROGMEM lcdSpecial[7][8] = {
    {0b00000000, 0b00000000, 0b00000000, 0b01111110, 0b01111110, 0b00000000, 0b00000000, 0b00000000}, // Dash (-)
    {0b00000000, 0b00000000, 0b00000000, 0b00000000, 0b00000000, 0b00000000, 0b00000000, 0b00000000}, // Space
    {0b00000000, 0b00000000, 0b00000000, 0b00000000, 0b00000000, 0b00111100, 0b00111100, 0b00000000}, // Colon (:)
    {0b00000110, 0b00000110, 0b00000110, 0b00000110, 0b00000000, 0b00000110, 0b00000110, 0b00000000}, // Degree (°)
    {0b00011000, 0b00011000, 0b00000000, 0b00000000, 0b00000000, 0b00000000, 0b00000000, 0b00000000}, // Apostrophe (')
    {0b00000000, 0b00000000, 0b01111100, 0b00000000, 0b01111100, 0b00000000, 0b00000000, 0b00000000}, // Equals (=)
    {0b00000000, 0b00000000, 0b01100110, 0b01100110, 0b00000000, 0b00000000, 0b00000000, 0b00000000}  // Double dot (..)
};

// ========== OBJECTS ==========
MD_Parola display = MD_Parola(HARDWARE_TYPE, DATA_PIN, CLK_PIN, CS_PIN, MAX_DEVICES);
RTC_DS3231 rtc;
BluetoothSerial SerialBT;

// ========== DIGIT DRAWING FUNCTIONS ==========
#define DIGIT_WIDTH 6
#define LETTER_WIDTH 6
#define TOTAL_COLS (MAX_DEVICES * 8) // 6 * 8 = 48

// Positions for digits and colons
#define H1_POS 1  // Hour/1st-group tens
#define H2_POS 8  // Hour/1st-group ones
#define C1_POS 15 // First colon/slash
#define M1_POS 18 // Minute/2nd-group tens
#define M2_POS 25 // Minute/2nd-group ones
#define C2_POS 32 // Second colon/slash (SS or YY)
#define S1_POS 35 // Second/3rd-group tens
#define S2_POS 42 // Second/3rd-group ones
#define S3_POS 34 // mode 12 am/pm
#define S4_POS 41 // mode 12 am pm

// Positions for 3-letter words (like SUN, MON, etc.)
#define L1_POS 2
#define L2_POS 9
#define L3_POS 16  // First letter position
#define L4_POS 23  // Second letter position
#define L5_POS 30  // Third letter position
#define L6_POS 37  // Third letter position
#define L7_POS 6
#define L8_POS 13
#define L9_POS 20  // First letter position
#define L10_POS 27 // Second letter position
#define L11_POS 34 // Third letter position

// Mirror fix for FC16_HW display
uint8_t mapCol(uint8_t col)
{
  return (TOTAL_COLS - 1) - col;
}

// Draw a single digit
void drawDigit(uint8_t digit, uint8_t startCol)
{
  if (digit > 9)
    return;
  for (uint8_t row = 0; row < 8; row++)
  {
    uint8_t rowData = pgm_read_byte(&lcdDigits[digit][row]);
    for (uint8_t col = 0; col < DIGIT_WIDTH; col++)
    {
      bool pixel = (rowData >> (DIGIT_WIDTH - col)) & 0x01;
      display.getGraphicObject()->setPoint(row, mapCol(startCol + col), pixel);
    }
  }
}

// Draw a single letter (A-Z, a-z)
void drawLetter(uint8_t letterIndex, uint8_t startCol)
{
  if (letterIndex > 52)
    return;
  for (uint8_t row = 0; row < 8; row++)
  {
    uint8_t rowData = pgm_read_byte(&lcdAlpha[letterIndex][row]);
    for (uint8_t col = 0; col < LETTER_WIDTH; col++)
    {
      bool pixel = (rowData >> (LETTER_WIDTH - col)) & 0x01;
      display.getGraphicObject()->setPoint(row, mapCol(startCol + col), pixel);
    }
  }
}

// Draw a special character
void drawSpecial(uint8_t specialIndex, uint8_t startCol)
{
  if (specialIndex > 6)
    return;
  for (uint8_t row = 0; row < 8; row++)
  {
    uint8_t rowData = pgm_read_byte(&lcdSpecial[specialIndex][row]);
    for (uint8_t col = 0; col < LETTER_WIDTH; col++)
    {
      bool pixel = (rowData >> (LETTER_WIDTH - col)) & 0x01;
      display.getGraphicObject()->setPoint(row, mapCol(startCol + col), pixel);
    }
  }
}

// Draw/clear colon
void drawColon(uint8_t col, bool state)
{
  display.getGraphicObject()->setPoint(2, mapCol(col), state);
  display.getGraphicObject()->setPoint(5, mapCol(col), state);
}

// Draw complete time (Used for Mode 0 - HH:MM:SS)
void drawCustomTime(uint8_t g1, uint8_t g2, uint8_t g3, bool showColon)
{
  display.getGraphicObject()->clear();
  // Group 1 (HH / DD)
  drawDigit(g1 / 10, H1_POS);
  drawDigit(g1 % 10, H2_POS);
  drawColon(C1_POS, showColon);
  // Group 2 (MM / MM)
  drawDigit(g2 / 10, M1_POS);
  drawDigit(g2 % 10, M2_POS);
  drawColon(C2_POS, showColon);
  // Group 3 (SS / YY)
  drawDigit(g3 / 10, S1_POS);
  drawDigit(g3 % 10, S2_POS);
}

// Draw slash for date format
void drawSlash(uint8_t col)
{
  display.getGraphicObject()->setPoint(1, mapCol(col), true);
  display.getGraphicObject()->setPoint(2, mapCol(col), true);
  display.getGraphicObject()->setPoint(3, mapCol(col), false);
  display.getGraphicObject()->setPoint(4, mapCol(col), false);
  display.getGraphicObject()->setPoint(5, mapCol(col), true);
  display.getGraphicObject()->setPoint(6, mapCol(col), true);
}

// Draw date with slashes (DD/MM/YY) - FIXED VERSION
void drawDate(uint8_t day, uint8_t month, uint16_t year)
{
  display.getGraphicObject()->clear();
  
  // Extract last 2 digits of year
  uint8_t year2digit = year % 100;
  
  // Day (ensure 2 digits)
  drawDigit(day / 10, H1_POS);
  drawDigit(day % 10, H2_POS);
  
  // Slash 1
  drawSlash(C1_POS);
  
  // Month (ensure 2 digits)
  drawDigit(month / 10, M1_POS);
  drawDigit(month % 10, M2_POS);
  
  // Slash 2
  drawSlash(C2_POS);
  
  // Year (last 2 digits)
  drawDigit(year2digit / 10, S1_POS);
  drawDigit(year2digit % 10, S2_POS);
}

// Draw time with AM/PM (HH:MM AM/PM) - FIXED: Added colonState parameter
void drawTimeWithAMPM(uint8_t hour12, uint8_t minute, bool isPM, bool colonState)
{
  display.getGraphicObject()->clear();
  // Hour
  if (hour12 >= 10)
  {
    drawDigit(1, H1_POS);
    drawDigit(hour12 % 10, H2_POS);
  }
  else
  {
    drawDigit(0, H1_POS);
    drawDigit(hour12, H2_POS);
  }
  // Colon
  drawColon(C1_POS, colonState);
  // Minute
  drawDigit(minute / 10, M1_POS);
  drawDigit(minute % 10, M2_POS);
  // Space
  drawSpecial(1, C2_POS); // Space
  // AM/PM
  if (isPM)
  {
    drawLetter(15, S3_POS); // P
    drawLetter(12, S4_POS); // M
  }
  else
  {
    drawLetter(0, S3_POS);  // A
    drawLetter(12, S4_POS); // M
  }
}

// Draw day abbreviation (SUN, MON, TUE, etc.)
void drawDay(uint8_t dayOfWeek)
{
  display.getGraphicObject()->clear();
  // Map dayOfWeek (0=Sunday) to 3-letter abbreviations
  uint8_t letter1, letter2, letter3, letter4, letter5, letter6;
  if (dayOfWeek != 4 && dayOfWeek != 6)
  {
    switch (dayOfWeek)
    {
    case 0: // Sunday
      letter1 = 18; // S
      letter2 = 20; // U
      letter3 = 13; // N
      letter4 = 3;  // D
      letter5 = 0;  // A
      letter6 = 24; // Y
      break;
    case 1: // Monday
      letter1 = 12; // M
      letter2 = 14; // O
      letter3 = 13; // N
      letter4 = 3;  // D
      letter5 = 0;  // A
      letter6 = 24; // Y
      break;
    case 2: // Tuesday
      letter1 = 26; // T
      letter2 = 19; // U
      letter3 = 20;  // E
      letter4 = 4; // S
      letter5 = 18;  // D
      letter6 = 26;  // A
      break;
    case 3: // Wednesday
      letter1 = 22; // W
      letter2 = 4;  // E
      letter3 = 3;  // D
      letter4 = 13; // N
      letter5 = 4;  // E
      letter6 = 18; // S
      break;
    case 5: // Friday
      letter1 = 5;  // F
      letter2 = 17; // R
      letter3 = 8;  // I
      letter4 = 3;  // D
      letter5 = 0;  // A
      letter6 = 24; // Y
      break;
    default:
      letter1 = letter2 = letter3 = letter4 = letter5 = letter6 = 1; // Space
    }
    drawLetter(letter1, L1_POS);
    drawLetter(letter2, L2_POS);
    drawLetter(letter3, L3_POS);
    drawLetter(letter4, L4_POS);
    drawLetter(letter5, L5_POS);
    drawLetter(letter6, L6_POS);
  }
  else
  {
    switch (dayOfWeek)
    {
    case 4: // thursday
      letter1 = 19; // T
      letter2 = 7;  // H
      letter3 = 20; // U
      letter4 = 17; // R
      letter5 = 18; // S
      break;
    case 6: // Saturday
      letter1 = 18; // S
      letter2 = 0;  // A
      letter3 = 19; // T
      letter4 = 20; // U
      letter5 = 17; // R
      break;
    default:
      letter1 = letter2 = letter3 = letter4 = letter5 = 1; // Space
    }
    drawLetter(letter1, L7_POS);
    drawLetter(letter2, L8_POS);
    drawLetter(letter3, L9_POS);
    drawLetter(letter4, L10_POS);
    drawLetter(letter5, L11_POS);
  }
}

// Draw temperature (e.g., T=12C)
void drawTemperature(int8_t temp)
{
  display.getGraphicObject()->clear();
  // Draw "T="
  drawLetter(19, 5);   // T
  drawSpecial(5, 11);  // Equals sign (=)
  // Temperature tens digit
  if (temp >= 10)
  {
    drawDigit(temp / 10, M1_POS);
    drawDigit(temp % 10, M2_POS);
  }
  else
  {
    // For single digit, show with leading space
    drawSpecial(1, M1_POS); // Space
    drawDigit(temp, M2_POS);
  }
  // Letter C for Celsius
  drawLetter(2, 33); // C
}


// Draw custom text message (centered, static, no blink) - FIXED FOR LCD STYLE
// Draw custom text message (centered, static, no blink) - FIXED FOR LCD STYLE
void drawCustomText(const char *text)
{
  display.getGraphicObject()->clear();
  // Calculate total width with extra spacing
  uint16_t total_width = 0;
  for (const char *p = text; *p; p++)
  {
    if (*p >= '0' && *p <= '9' || *p >= 'A' && *p <= 'Z' || *p >= 'a' && *p <= 'z')
    {
      total_width += 7; // 6 + 1 space
    }
    else if (*p == ':')
    {
      total_width += 4; // 3 + 1 space
    }
    else if (*p == ' ')
    {
      total_width += 4; // 3 + 1 extra
    }
  }
  if (total_width > 0)
    total_width -= 1; // Remove last space
  uint8_t start_col = (TOTAL_COLS - total_width) / 2; // FIXED: Variable name
  for (const char *p = text; *p; p++)
  {
    if (*p >= '0' && *p <= '9')
    {
      drawDigit(*p - '0', start_col);
      start_col += 7; // FIXED: Changed start_col to start_col (consistent)
    }
    else if (*p >= 'A' && *p <= 'Z')
    {
      drawLetter(*p - 'A', start_col);
      start_col += 7;
    }
    else if (*p >= 'a' && *p <= 'z')
    {
      drawLetter(*p - 'a' + 26, start_col);
      start_col += 7;
    }
    else if (*p == ':')
    {
      drawColon(start_col + 1, true); // Center colon in 4 cols
      start_col += 4;
    }
    else if (*p == ' ')
    {
      start_col += 4;
    }
  }
}

// NEW: Draw custom text with LCD font (static, no animation) - FIXED
// Replace the existing drawLCDStaticText function with this corrected version:
void drawLCDStaticText(const char *text)
{
    display.getGraphicObject()->clear();
    
    // Calculate starting position to center the text
    int textLength = strlen(text);
    int totalWidth = textLength * 7; // Each character is 6px wide + 1px space
    int startCol = (TOTAL_COLS - totalWidth) / 2;
    if (startCol < 0) startCol = 0;
    
    for (int i = 0; i < textLength; i++)
    {
        char c = text[i];
        if (c >= '0' && c <= '9')
        {
            drawDigit(c - '0', startCol);
            startCol += 7;
        }
        else if (c >= 'A' && c <= 'Z')
        {
            drawLetter(c - 'A', startCol);
            startCol += 7;
        }
        else if (c >= 'a' && c <= 'z')
        {
            drawLetter(c - 'a' + 26, startCol);
            startCol += 7;
        }
        else if (c == ' ')
        {
            // Space - just move forward
            startCol += 4;
        }
        else
        {
            // Handle special characters
            switch(c)
            {
                case ':':
                    drawColon(startCol + 1, true);
                    startCol += 4;
                    break;
                case '-':
                    drawSpecial(0, startCol);
                    startCol += 7;
                    break;
                case '=':
                    drawSpecial(5, startCol);
                    startCol += 7;
                    break;
                case '@':
                    // Simple @ symbol
                    drawSpecial(5, startCol); // Using = symbol for @
                    startCol += 7;
                    break;
                default:
                    // Unknown character - draw space
                    startCol += 4;
                    break;
            }
        }
    }
    
    // Force display update
    display.displayReset();
}

// FIXED VERSION: Draw custom text with LCD font (scrolling left animation) - NO FLICKER
void drawLCDScrollingText(const char *text, uint8_t scrollPosition) {
  // DON'T clear the display at the beginning - this causes flicker
  // display.getGraphicObject()->clear(); // REMOVE THIS LINE
  
  int textLength = strlen(text);
  int startCol = TOTAL_COLS - scrollPosition;
  
  // Instead of clearing, we'll update only the columns that need to change
  // But first, let's implement a double-buffer approach
  
  // Use the display buffer directly without clearing
  for (int i = 0; i < textLength; i++) {
    char c = text[i];
    int charStartCol = startCol + (i * 7);
    
    // Only draw if character is visible on screen
    if (charStartCol + 6 >= 0 && charStartCol < TOTAL_COLS) {
      if (c >= '0' && c <= '9') {
        drawDigit(c - '0', charStartCol);
      }
      else if (c >= 'A' && c <= 'Z') {
        drawLetter(c - 'A', charStartCol);
      }
      else if (c >= 'a' && c <= 'z') {
        drawLetter(c - 'a' + 26, charStartCol);
      }
      else if (c == ' ') {
        // For space, clear the area
        for (uint8_t row = 0; row < 8; row++) {
          for (uint8_t col = 0; col < 7; col++) {
            display.getGraphicObject()->setPoint(row, mapCol(charStartCol + col), false);
          }
        }
      }
      else {
        // Handle special characters
        switch(c) {
          case ':':
            // Clear the area first
            for (uint8_t row = 0; row < 8; row++) {
              for (uint8_t col = 0; col < 4; col++) {
                display.getGraphicObject()->setPoint(row, mapCol(charStartCol + col), false);
              }
            }
            // Draw colon
            drawColon(charStartCol + 1, true);
            break;
          case '-':
            drawSpecial(0, charStartCol);
            break;
          case '=':
            drawSpecial(5, charStartCol);
            break;
          default:
            // Unknown character, clear area
            for (uint8_t row = 0; row < 8; row++) {
              for (uint8_t col = 0; col < 7; col++) {
                display.getGraphicObject()->setPoint(row, mapCol(charStartCol + col), false);
              }
            }
            break;
        }
      }
    }
    
    // Clear the trailing space between characters (except for last character)
    if (i < textLength - 1) {
      int spaceCol = charStartCol + 6; // Position after the character
      if (spaceCol >= 0 && spaceCol < TOTAL_COLS) {
        display.getGraphicObject()->setColumn(mapCol(spaceCol), 0x00);
      }
    }
  }
  
  // Clear areas where text has scrolled away
  // Left side (where text has scrolled out)
  for (int col = 0; col < TOTAL_COLS - scrollPosition; col++) {
    if (col < 0 || col >= TOTAL_COLS) continue;
    bool hasText = false;
    
    // Check if this column should have text
    for (int i = 0; i < textLength; i++) {
      int charStartCol = (TOTAL_COLS - scrollPosition) + (i * 7);
      if (col >= charStartCol && col < charStartCol + 6) {
        hasText = true;
        break;
      }
    }
    
    if (!hasText) {
      display.getGraphicObject()->setColumn(mapCol(col), 0x00);
    }
  }
  
  // Right side (where text hasn't arrived yet)
  int textEndCol = (TOTAL_COLS - scrollPosition) + (textLength * 7);
  for (int col = textEndCol; col < TOTAL_COLS; col++) {
    if (col >= 0 && col < TOTAL_COLS) {
      display.getGraphicObject()->setColumn(mapCol(col), 0x00);
    }
  }
} 

// ========== FUNCTION DECLARATIONS ==========
void resetToClockMode();
void beepBTCommand(); // New function for BT command beep
void checkClockOffTimeout(); // New function for clock off timeout
bool checkPassword(); // NEW: Check if password is entered
void askForPassword(); // NEW: Ask for password via Bluetooth
void processPassword(const String& input); // NEW: Process password input
void processPasswordChange(const String& input); // NEW: Process password change
void startPasswordChangeProcess(); // NEW: Start password change process
void savePasswordToEEPROM(); // NEW: Save password to EEPROM
void loadPasswordFromEEPROM(); // NEW: Load password from EEPROM
// Function declarations
void activateAnimation(uint8_t styleNumber, const char* animationName);
// Add with other variables
bool lcdStaticMode = false;

// ========== GRAPHIC ANIMATION FUNCTIONS ==========
// These will be defined after setup
bool graphicMidline1(bool bInit);
bool graphicMidline2(bool bInit);
bool graphicScanner(bool bInit);
bool graphicRandom(bool bInit);
bool graphicSpectrum1(bool bInit);
bool graphicSpectrum2(bool bInit);
bool graphicHeartbeat(bool bInit);
bool graphicFade(bool bInit);
bool graphicHearts(bool bInit);
bool graphicBounceBall(bool bInit);
bool graphicWiper(bool bInit);
bool graphicScroller(bool bInit);
bool graphicEyes(bool bInit);
bool graphicArrowScroll(bool bInit);
bool graphicInvader(bool bInit);
bool graphicPacman(bool bInit);
bool graphicArrowRotate(bool bInit);
bool graphicSinewave(bool bInit);
bool graphicSnake(bool bInit);
bool graphicSpaceInvader(bool bInit);
bool graphicScrollingBar(bool bInit);
// 👇 নতুন ভেরিয়েবল - টাইম ফরম্যাট টগল
unsigned long lastIRTime = 0;
const unsigned long IR_DEBOUNCE = 200;
uint8_t powerCycleState = 0;
bool buzzerIRState = true;
// Textstyle সিকুয়েন্স (আপনার দেওয়া ক্রম অনুযায়ী)
uint8_t textStyleSequence[] = {26, 27, 1, 4, 2, 5, 9, 11, 16};
uint8_t sequenceIndex = 0;  // বর্তমান position
bool rptModeActive = false; // RPT mode চালু আছে কি না
// ========== VARIABLES ==========
uint8_t mode = 0;
bool colonState = false;
bool alarmEnabled = false;
bool stopwatchRunning = false;
bool alarmRinging = false;
bool stopwatchOver = false;
bool examEnabled = false;
bool examStarted = false;
bool examAlertActive = false;
bool alertDisplayed = false;
unsigned long examAlertStart = 0;
char examAlertMessage[20];
uint8_t displayedHour12 = 0;
uint8_t displayedMinute = 0;
uint8_t displayedSecond = 0;
uint8_t displayedStopwatchHours = 0;
uint8_t displayedStopwatchMinutes = 0;
uint8_t displayedStopwatchSeconds = 0;
uint8_t alarmHour12 = 12;
uint8_t alarmMinute = 0;
bool alarmAM = true;
uint8_t stopwatchHours = 0;
uint8_t stopwatchMinutes = 0;
uint8_t stopwatchSeconds = 0;
uint8_t examStartHour = 0;
uint8_t examStartMin = 0;
uint8_t examEndHour = 0;
uint8_t examEndMin = 0;
unsigned long lastSecond = 0;
unsigned long alarmStartTime = 0;
unsigned long stopwatchStartTime = 0;
unsigned long stopwatchTotalTime = 0;
unsigned long timeOverStartTime = 0;
DateTime now;
bool initialDraw = true;
bool stopwatchInitialDraw = true;
char displayBuffer[20];
unsigned long lastButtonCheck = 0;
bool displayNeedsUpdate = true;
bool use12HourFormat = true;


// ... আপনার আগের সব ভেরিয়েবল ...

char curMessage[100] = "Welcome";
uint16_t effectSpeed = 50; // Default speed
uint8_t textStyle = 1;     // Default style
  uint8_t currentHour = now.hour();
// 🔹 **এখানে এই ৫টি লাইন যোগ করুন:**
char lastSavedText[100] = "";      // শেষে save করা টেক্সট
// uint8_t textStyleSequence[] = {26, 27, 1, 4, 2, 5, 9, 11, 16};
// uint8_t sequenceIndex = 0;         // বর্তমান position
// bool rptModeActive = false;        // RPT mode চালু আছে কি না
bool textSavedFlag = false;        // টেক্সট save করা হয়েছে কি না

char digitBuffer[3] = {0}; // Store digits for two-digit numbers
uint8_t bufferIndex = 0;
unsigned long lastDigitTime = 0;
const unsigned long DIGIT_TIMEOUT = 80000;

// INFO MODE variables
unsigned long infoModeStartTime = 0;
uint8_t infoDisplayState = 0; // 0=Date, 1=Time, 2=Day, 3=Temperature
bool infoModeNeedsUpdate = true;

// BEEPING SYSTEM
uint8_t lastSecondBeeped = 255;
bool beepActive = false;
unsigned long beepStartTime = 0;
uint16_t beepDuration = 0;
bool continuousBeep = false;
bool buzzerEnabled = true; // New: Software buzzer control

// Temperature variables
int8_t temperature = 0;
unsigned long lastTempRead = 0;
const unsigned long TEMP_READ_INTERVAL = 30000; // Read temperature every 30 seconds

// Bluetooth text mode variables
//char curMessage[100] = "Welcome";
// uint16_t effectSpeed = 50; // Default speed
// uint8_t textStyle = 1;     // Default style



// 2 seconds to complete two digits
const unsigned long SINGLE_DIGIT_TIMEOUT = 100; // 100ms for single digit auto-set
// Alarm skip for today
uint32_t alarmSkipDay = 0;

// STYLE MODE variables
bool styleModeActive = false;
bool textEffectMode = false;
bool specificAnimationMode = false;
bool daftPunkMode = false;
bool clockMode = false;
uint8_t specificAnimation = 0;
uint8_t currentTextStyle = 0;
uint16_t currentGlobalSpeed = 0; // 0 means use default
uint8_t currentGlobalBrightness = 3;
char newMessage[100];
bool newMessageAvailable = false;
bool speedChanged = false;
unsigned long lastSpeedChange = 0;

// CLOCK OFF SYSTEM - NEW VARIABLES
bool clockOff = false; // If true, display is completely off/blank
unsigned long clockOffUntil = 0; // Timestamp when clock should turn back on (0 = indefinite)

// NEW: PASSWORD SYSTEM VARIABLES
bool passwordEntered = false;
bool passwordAsked = false;
char storedPassword[MAX_PASSWORD_LENGTH + 1] = DEFAULT_PASSWORD;
char tempNewPassword[MAX_PASSWORD_LENGTH + 1] = "";
uint8_t passwordAttempts = 0;
unsigned long lastPasswordAttempt = 0;
const uint8_t MAX_PASSWORD_ATTEMPTS = 3;
const unsigned long PASSWORD_COOLDOWN = 30000; // 30 seconds cooldown after max attempts
PasswordChangeState passwordChangeState = PASSWORD_CHANGE_NONE;
bool btConnected = false; // Track Bluetooth connection status
bool initialConnectionDone = false; // Track if initial connection and authentication is done

// For style animations
uint32_t prevTimeDemo = 0;
uint8_t timeDemo = 6;
uint8_t currentState = 0;
bool restartAnim = true;
uint32_t prevTimeAnim = 0;

// NEW: LCD SCROLLING VARIABLES
uint8_t lcdScrollPosition = 0;
unsigned long lastLCDScroll = 0;
uint16_t lcdScrollSpeed = 100; // ms per scroll step (variable, not const)

// Real Daft Punk Messages
const char *daftMessages[] = {
  "SCIENCE",
  "MUSIC", 
  "ELECTRONIC",
  "ROBOTICS",
  "FUTURE",
  "DREAM",
};

// ========== EEPROM FUNCTIONS ==========
void saveAlarmToEEPROM()
{
  EEPROM.write(EEPROM_ALARM_HOUR, alarmHour12);
  EEPROM.write(EEPROM_ALARM_MINUTE, alarmMinute);
  EEPROM.write(EEPROM_ALARM_AM, alarmAM ? 1 : 0);
  EEPROM.write(EEPROM_ALARM_ENABLED, alarmEnabled ? 1 : 0);
  EEPROM.write(EEPROM_MAGIC_NUMBER, MAGIC_NUM);
  EEPROM.put(EEPROM_ALARM_SKIP, alarmSkipDay);
  EEPROM.commit();
  // Optional: Beep to confirm save
  beep(BEEP_BUTTON_FREQ, 50);
}

void loadAlarmFromEEPROM()
{
  // Check if valid data exists
  if (EEPROM.read(EEPROM_MAGIC_NUMBER) == MAGIC_NUM)
  {
    alarmHour12 = EEPROM.read(EEPROM_ALARM_HOUR);
    alarmMinute = EEPROM.read(EEPROM_ALARM_MINUTE);
    alarmAM = EEPROM.read(EEPROM_ALARM_AM) == 1;
    alarmEnabled = EEPROM.read(EEPROM_ALARM_ENABLED) == 1;
    EEPROM.get(EEPROM_ALARM_SKIP, alarmSkipDay);
    // Validate loaded data
    if (alarmHour12 < 1 || alarmHour12 > 12)
      alarmHour12 = 12;
    if (alarmMinute > 59)
      alarmMinute = 0;
  }
}

void forceResetToClock() {
  Serial.println("\n=== FORCE RESET TO CLOCK ===");
  
  // সব ভেরিয়েবল রিসেট
  mode = 0;
  rptModeActive = false;
  sequenceIndex = 0;
  styleModeActive = false;
  textEffectMode = false;
  specificAnimationMode = false;
  daftPunkMode = false;
  clockMode = false;
  lcdStaticMode = false;
  
  initialDraw = true;
  displayNeedsUpdate = true;
  stopwatchInitialDraw = true;
  
  // ডিসপ্লে ক্লিয়ার
  display.displayClear();
  display.getGraphicObject()->clear();
  display.displayReset();
  
  // সেটিংস রিসেট
  display.setTextAlignment(PA_CENTER);
  display.setSpeed(0);
  display.setPause(0);
  
  Serial.println("Force reset complete");
  Serial.println("=== RESET DONE ===\n");
  
  // বীপ
  beep(BEEP_BUTTON_FREQ, 100);
  delay(100);
  beep(BEEP_BUTTON_FREQ, 100);
}



// ========== IR REMOTE FUNCTIONS ==========
void setupIRRemote() {
  IrReceiver.begin(IR_RECEIVER_PIN, ENABLE_LED_FEEDBACK);
  Serial.println("IR Remote Initialized (NEC Protocol)");
}

void handleIRRemote() {
  if (IrReceiver.decode()) {
    unsigned long currentTime = millis();
    
    // Debounce check
    if (currentTime - lastIRTime > IR_DEBOUNCE) {
      lastIRTime = currentTime;
      
      // Print debug info
      // Serial.print("IR - Addr: 0x");
      // Serial.print(IrReceiver.decodedIRData.address, HEX);
      // Serial.print(", Cmd: 0x");
      // Serial.print(IrReceiver.decodedIRData.command, HEX);
      
      // Play beep for any IR signal
     // beep(BEEP_BUTTON_FREQ, 50);
      
      // Check if it's our remote (address should be 0x80)
      if (IrReceiver.decodedIRData.address == NEC_ADDRESS) {
        // Handle based on command
        handleIRCommand(IrReceiver.decodedIRData.command);
      }
    }
    
    // Resume receiver
    IrReceiver.resume();
  }
}


void updateDigitDisplay() {
  if (bufferIndex == 0) return;
  
  char temp[10];
  snprintf(temp, sizeof(temp), "%02d", atoi(digitBuffer));
  
  display.displayClear();
  display.getGraphicObject()->clear();
  display.setTextAlignment(PA_CENTER);
  display.print(temp);
}

void handleIRCommand(uint8_t command) {
  switch(command) {
    case IR_POWER_CMD:
      Serial.println(" - POWER");
      handleIRPowerButton();
      break;
      
    case IR_MODE_CMD:
      Serial.println(" - MODE");
      modeSelectAction();
      break;
      
    case IR_MUTE_CMD:
      Serial.println(" - MUTE");
      handleIRMuteButton();
      break;
      
    case IR_HOLD_CMD:
      Serial.println(" - HOLD/SET");
      setConfirmAction();
      break;
      
    case IR_PREV_CMD:
      Serial.println(" - PREV");
      handleIRPrevButton();
      break;
      
    case IR_NEXT_CMD:
      Serial.println(" - NEXT");
      handleIRNextButton();
      break;
      
    case IR_EQ_CMD:
      Serial.println(" - EQ/INFO");
      handleIREQButton();
      break;
      
    case IR_VOL_MINUS_CMD:
      Serial.println(" - VOL-");
      handleIRVolMinus();
      break;
      
    case IR_VOL_PLUS_CMD:
      Serial.println(" - VOL+");
      handleIRVolPlus();
      break;
      
    case IR_RPT_CMD:
      Serial.println(" - RPT");
      handleIRRPTButton();
      break;
      
    case IR_USD_CMD:
      Serial.println(" - U/SD/DISCARD");
      discardAction();
      break;
      
    case IR_0_CMD:
      Serial.println(" - 0");
      handleIRDigit(0);
      break;
      
    case IR_1_CMD:
      Serial.println(" - 1");
      handleIRDigit(1);
      break;
      
    case IR_2_CMD:
      Serial.println(" - 2");
      handleIRDigit(2);
      break;
      
    case IR_3_CMD:
      Serial.println(" - 3");
      handleIRDigit(3);
      break;
      
    case IR_4_CMD:
      Serial.println(" - 4");
      handleIRDigit(4);
      break;
      
    case IR_5_CMD:
      Serial.println(" - 5");
      handleIRDigit(5);
      break;
      
    case IR_6_CMD:
      Serial.println(" - 6");
      handleIRDigit(6);
      break;
      
    case IR_7_CMD:
      Serial.println(" - 7");
      handleIRDigit(7);
      break;
      
    case IR_8_CMD:
      Serial.println(" - 8");
      handleIRDigit(8);
      break;
      
    case IR_9_CMD:
      Serial.println(" - 9");
      handleIRDigit(9);
      break;
      
    default:
      Serial.print(" - Unknown command: 0x");
      Serial.println(command, HEX);
      break;
  }
}


// Save individual style speed to EEPROM
void saveStyleSpeedToEEPROM() {
  if (specificAnimationMode && specificAnimation >= 0 && specificAnimation <= 20) {
    EEPROM.put(EEPROM_STYLE_SPEEDS + (specificAnimation * 2), currentGlobalSpeed);
    EEPROM.commit();
    Serial.print("Style ");
    Serial.print(specificAnimation);
    Serial.print(" speed saved to EEPROM: ");
    Serial.println(currentGlobalSpeed);
  }
}

// Save individual textstyle speed to EEPROM
void saveTextStyleSpeedToEEPROM() {
  if (textEffectMode && currentTextStyle >= 1 && currentTextStyle <= 27) {
    EEPROM.put(EEPROM_TEXTSTYLE_SPEEDS + (currentTextStyle * 2), currentGlobalSpeed);
    EEPROM.commit();
    Serial.print("Textstyle ");
    Serial.print(currentTextStyle);
    Serial.print(" speed saved to EEPROM: ");
    Serial.println(currentGlobalSpeed);
  }
}

// Load all speeds from EEPROM on startup
void loadAllSpeedsFromEEPROM() {
  // Load style speeds
  for (int i = 0; i < 21; i++) {
    uint16_t savedSpeed;
    EEPROM.get(EEPROM_STYLE_SPEEDS + (i * 2), savedSpeed);
    if (savedSpeed >= 10 && savedSpeed <= 5000) {
      defaultStyleSpeeds[i] = savedSpeed;
    }
  }
  
  // Load textstyle speeds
  for (int i = 1; i < 28; i++) {
    uint16_t savedSpeed;
    EEPROM.get(EEPROM_TEXTSTYLE_SPEEDS + (i * 2), savedSpeed);
    if (savedSpeed >= 10 && savedSpeed <= 2000) {
      defaultTextStyleSpeeds[i] = savedSpeed;
    }
  }
}

// Reset to default speeds
void resetToDefaultSpeeds() {
  // Reset style speeds
  uint16_t defaultStyleSpeedsReset[21] = {
    100, 300, 200, 200, 400, 150, 100, 120, 150, 80,
    120, 50, 100, 100, 80, 100, 200, 100, 150, 200, 300
  };
  
  // Reset textstyle speeds
  uint16_t defaultTextStyleSpeedsReset[28] = {
    0, 0, 100, 100, 80, 80, 100, 100, 120, 120,
    150, 150, 100, 120, 200, 180, 250, 80, 80,
    200, 200, 0, 100, 100, 100, 80, 0, 80
  };
  
  // Save to EEPROM
  for (int i = 0; i < 21; i++) {
    EEPROM.put(EEPROM_STYLE_SPEEDS + (i * 2), defaultStyleSpeedsReset[i]);
    defaultStyleSpeeds[i] = defaultStyleSpeedsReset[i];
  }
  
  for (int i = 1; i < 28; i++) {
    EEPROM.put(EEPROM_TEXTSTYLE_SPEEDS + (i * 2), defaultTextStyleSpeedsReset[i]);
    defaultTextStyleSpeeds[i] = defaultTextStyleSpeedsReset[i];
  }
  
  EEPROM.commit();
  Serial.println("All speeds reset to default");
}


// IR Button Handlers
void handleIRPowerButton() {
  powerCycleState = (powerCycleState + 1) % 3;
  
  switch(powerCycleState) {
    case 0:
    beep(BEEP_BUTTON_FREQ, 100); // Clock ON (12-hour)
      clockOff = false;
      clockOffUntil = 0;
      use12HourFormat = true;
      saveHourFormatToEEPROM();
      saveClockOffStatus();
      resetToClockMode();
      Serial.println("IR: Clock ON (12-hour)");
      break;
      
    case 1: // 24-hour format
    beep(BEEP_BUTTON_FREQ, 100);
      use12HourFormat = false;
        
      saveHourFormatToEEPROM();
      initialDraw = true;
      displayNeedsUpdate = true;
      Serial.println("IR: 24-hour format");
      break;
      
    case 2:
     beep(BEEP_BUTTON_FREQ, 100); // Clock OFF
      clockOff = true;
       
      clockOffUntil = 0;
      saveClockOffStatus();
      clearDisplayCompletely();
      Serial.println("IR: Clock OFF");
      break;
  }
}

void handleIRMuteButton() {
  buzzerIRState = !buzzerIRState;
  buzzerEnabled = buzzerIRState;
  
  if (buzzerIRState) {
      beep(BEEP_BUTTON_FREQ, 100);
    Serial.println("IR: Buzzer ON");
  
  } else {
        beep(BEEP_BUTTON_FREQ, 100);
    stopBuzzer();
    Serial.println("IR: Buzzer OFF");

  }
}

void handleIRPrevButton() {
  if (styleModeActive) {
    if (textEffectMode) {
      // Textstyle mode: স্পিড 5ms করে বাড়ায় (Max: 2000ms)
      if (currentGlobalSpeed < 2000) {
        currentGlobalSpeed += 5;
        beep(BEEP_BUTTON_FREQ, 100);
      } else {
        currentGlobalSpeed = 2000;
      }
      speedChanged = true;
      lastSpeedChange = millis();
      saveTextStyleSpeedToEEPROM();
      Serial.print("IR [Textstyle]: Speed increased to ");
      Serial.print(currentGlobalSpeed);
      Serial.print("ms (Step: +5ms)");
      Serial.println();
    } 
    else if (specificAnimationMode || daftPunkMode) {
      // Style/Animation mode: স্পিড 100ms করে বাড়ায় (Max: 5000ms)
      if (currentGlobalSpeed < 5000) {
        currentGlobalSpeed += 100;
        beep(BEEP_BUTTON_FREQ, 100);
      } else {
        currentGlobalSpeed = 5000;
      }
      speedChanged = true;
      lastSpeedChange = millis();
      saveStyleSpeedToEEPROM();
      Serial.print("IR [Style]: Speed increased to ");
      Serial.print(currentGlobalSpeed);
      Serial.print("ms (Step: +100ms)");
      Serial.println();
    }
    // 👇 NEW: style(0) এর জন্য speed control
    else if (!textEffectMode && !specificAnimationMode && !daftPunkMode && !clockMode) {
      // style(0) - Text Scrolling mode
      if (currentGlobalSpeed < 2000) {
        currentGlobalSpeed += 5;
        beep(BEEP_BUTTON_FREQ, 100);
      } else {
        currentGlobalSpeed = 2000;
      }
      speedChanged = true;
      lastSpeedChange = millis();
      Serial.print("IR [style(0)]: Speed increased to ");
      Serial.print(currentGlobalSpeed);
      Serial.print("ms (Step: +5ms)");
      Serial.println();
    }
  } 
  else if (mode >= 3 && mode <= 8 || mode >= 14 && mode <= 17) {
    decrementValue();
    beep(BEEP_BUTTON_FREQ, 100);
  }
}

void handleIRNextButton() {
  if (styleModeActive) {
    if (textEffectMode) {
      // Textstyle mode: স্পিড 5ms করে কমায়
      if (currentGlobalSpeed > 10) {
        currentGlobalSpeed -= 5;
        beep(BEEP_BUTTON_FREQ, 100);
      } else if (currentGlobalSpeed > 0) {
        currentGlobalSpeed = 10;
      }
      speedChanged = true;
      lastSpeedChange = millis();
      saveTextStyleSpeedToEEPROM();
      Serial.print("IR [Textstyle]: Speed decreased to ");
      Serial.print(currentGlobalSpeed);
      Serial.print("ms (Step: -5ms)");
      Serial.println();
    } 
    else if (specificAnimationMode || daftPunkMode) {
      // Style/Animation mode: স্পিড 100ms করে কমায়
      if (currentGlobalSpeed > 10) {
        currentGlobalSpeed -= 100;
        beep(BEEP_BUTTON_FREQ, 100);
      } else if (currentGlobalSpeed > 0) {
        currentGlobalSpeed = 10;
        beep(BEEP_BUTTON_FREQ, 100);
      }
      speedChanged = true;
      lastSpeedChange = millis();
      saveStyleSpeedToEEPROM();
      Serial.print("IR [Style]: Speed decreased to ");
      Serial.print(currentGlobalSpeed);
      Serial.print("ms (Step: -100ms)");
      Serial.println();
    }
    // 👇 NEW: style(0) এর জন্য speed control
    else if (!textEffectMode && !specificAnimationMode && !daftPunkMode && !clockMode) {
      // style(0) - Text Scrolling mode
      if (currentGlobalSpeed > 10) {
        currentGlobalSpeed -= 5;
        beep(BEEP_BUTTON_FREQ, 100);
      } else if (currentGlobalSpeed > 0) {
        currentGlobalSpeed = 10;
      }
      speedChanged = true;
      lastSpeedChange = millis();
      Serial.print("IR [style(0)]: Speed decreased to ");
      Serial.print(currentGlobalSpeed);
      Serial.print("ms (Step: -5ms)");
      Serial.println();
    }
  } 
  else if (mode >= 3 && mode <= 8 || mode >= 14 && mode <= 17) {
    incrementValue();
    beep(BEEP_BUTTON_FREQ, 100);
  }
}

// void handleIRNextButton() {
//   if (styleModeActive) {
//     if (textEffectMode) {
//       // Textstyle mode: স্পিড 5ms করে কমায়
//       if (currentGlobalSpeed > 10) {
//         currentGlobalSpeed -= 5;
//       } else if (currentGlobalSpeed > 0) {
//         currentGlobalSpeed = 10;
//       }
//       speedChanged = true;
//       lastSpeedChange = millis();
//       saveTextStyleSpeedToEEPROM();
//       Serial.print("IR [Textstyle]: Speed decreased to ");
//       Serial.print(currentGlobalSpeed);
//       Serial.print("ms (Step: -5ms)");
//       Serial.println();
//     } 
//     else if (specificAnimationMode || daftPunkMode) {
//       // Style/Animation mode: স্পিড 100ms করে কমায়
//       if (currentGlobalSpeed > 10) {
//         currentGlobalSpeed -= 100;
//       } else if (currentGlobalSpeed > 0) {
//         currentGlobalSpeed = 10;
//       }
//       speedChanged = true;
//       lastSpeedChange = millis();
//       saveStyleSpeedToEEPROM();
//       Serial.print("IR [Style]: Speed decreased to ");
//       Serial.print(currentGlobalSpeed);
//       Serial.print("ms (Step: -100ms)");
//       Serial.println();
//     }
//   } 
//   else if (mode >= 3 && mode <= 8 || mode >= 14 && mode <= 17) {
//     //decrementValue();
//     incrementValue();
//   }
// }


// void handleIRPrevButton() {
//   if (styleModeActive) {
//     if (textEffectMode) {
//       // Textstyle mode: স্পিড 5ms করে বাড়ায় (Max: 2000ms)
//       if (currentGlobalSpeed < 2000) {
//         currentGlobalSpeed += 5;
//       } else {
//         currentGlobalSpeed = 2000;
//       }
//       speedChanged = true;
//       lastSpeedChange = millis();
//       saveTextStyleSpeedToEEPROM();
//       Serial.print("IR [Textstyle]: Speed increased to ");
//       Serial.print(currentGlobalSpeed);
//       Serial.print("ms (Step: +5ms)");
//       Serial.println();
//     } 
//     else if (specificAnimationMode || daftPunkMode) {
//       // Style/Animation mode: স্পিড 100ms করে বাড়ায় (Max: 5000ms)
//       if (currentGlobalSpeed < 5000) {
//         currentGlobalSpeed += 100;
//       } else {
//         currentGlobalSpeed = 5000;
//       }
//       speedChanged = true;
//       lastSpeedChange = millis();
//       saveStyleSpeedToEEPROM();
//       Serial.print("IR [Style]: Speed increased to ");
//       Serial.print(currentGlobalSpeed);
//       Serial.print("ms (Step: +100ms)");
//       Serial.println();
//     }
//   } 
//   else if (mode >= 3 && mode <= 8 || mode >= 14 && mode <= 17) {
//     decrementValue();
//   }
// }



void handleIREQButton() {
  // Activate INFO mode
  styleModeActive = false;
  textEffectMode = false;
  specificAnimationMode = false;
  daftPunkMode = false;
  clockMode = false;
  
  mode = 18;
  infoModeStartTime = millis();
   beep(2700, 100);
  infoDisplayState = 0;
  infoModeNeedsUpdate = true;
  initialDraw = true;
  displayNeedsUpdate = true;
 
  display.displayClear();
  display.getGraphicObject()->clear();
  
  Serial.println("IR: INFO Mode activated");
}

void handleIRVolMinus() {
  if (currentGlobalBrightness > 0) {
    currentGlobalBrightness--;
     beep(2700, 50);
    display.setIntensity(currentGlobalBrightness);
    saveGlobalSettingsToEEPROM();
    
    if (styleModeActive) {
      initialDraw = true;
    }
    
    Serial.print("IR: Brightness decreased to ");
    Serial.println(currentGlobalBrightness);
  }
}

void handleIRVolPlus() {
  if (currentGlobalBrightness < 15) {
    currentGlobalBrightness++;
     beep(2700, 50);
    display.setIntensity(currentGlobalBrightness);
    saveGlobalSettingsToEEPROM();
    
    if (styleModeActive) {
      initialDraw = true;
    }
    
    Serial.print("IR: Brightness increased to ");
    Serial.println(currentGlobalBrightness);
  }
}

void handleIRRPTButton() {
  Serial.println("IR: RPT button");
  beep(BEEP_BUTTON_FREQ, 50);
  
  if (!rptModeActive) {
    // প্রথমবার RPT চাপলে
    rptModeActive = true;
    sequenceIndex = 0;
    Serial.println("RPT mode ON");
  } else {
    // পরের বার RPT চাপলে পরের স্টাইলে যাবে
    sequenceIndex++;
    if (sequenceIndex >= sizeof(textStyleSequence) / sizeof(textStyleSequence[0])) {
      sequenceIndex = 0; // লুপ
    }
    Serial.print("RPT: Next style #");
    Serial.println(sequenceIndex);
  }
  
  // বর্তমান স্টাইল এক্টিভেট করুন
  activateRPTTextStyle();
}

void handleIRUSDButton() {
  Serial.println("IR: U/SD/DISCARD button pressed");
  beep(BEEP_BUTTON_FREQ, 100);
  delay(100);
  beep(BEEP_BUTTON_FREQ, 100);
  
  Serial.print("Current rptModeActive: ");
  Serial.println(rptModeActive);
  
  // 🔹 শুধুমাত্র RPT মোডের জন্য
  if (rptModeActive) {
    Serial.println("RPT mode is ACTIVE - turning it OFF");
    
    // 1. RPT মোড বন্ধ করুন
    rptModeActive = false;
    sequenceIndex = 0;
    
    // 2. স্টাইল মোড ভেরিয়েবল রিসেট করুন
    styleModeActive = false;
    textEffectMode = false;
    specificAnimationMode = false;
    daftPunkMode = false;
    clockMode = false;
    lcdStaticMode = false;
    
    // 3. ঘড়ি মোডে ফিরে যান
    mode = 0;
    initialDraw = true;
    displayNeedsUpdate = true;
    stopwatchInitialDraw = true;
    
    // 4. ডিসপ্লে রিসেট করুন
    display.displayClear();
    display.getGraphicObject()->clear();
    display.displayReset();
    
    Serial.println("RPT mode OFF → Clock mode activated");
    
    // 5. বর্তমান সময় দেখান
    updateTimeWithPreciseBeep();
    updateDisplayedClockTime();
    
    // 🔹 এলার্ম/টাইমার/পরীক্ষা মোড অপরিবর্তিত রাখুন
    // alarmEnabled, stopwatchRunning, examEnabled - NO CHANGE
    
  } 
  else {
    // 🔹 RPT মোড OFF থাকলে নরমাল discardAction কল করুন
    Serial.println("RPT mode is NOT active - calling normal discardAction");
    discardAction();
  }
}


void activateRPTTextStyle() {
  if (!rptModeActive) return;
  
  uint8_t currentStyle = textStyleSequence[sequenceIndex];
  
  // Style mode activate করুন
  daftPunkMode = false;
  specificAnimationMode = false;
  textEffectMode = true;
  clockMode = false;
  styleModeActive = true;
  currentTextStyle = currentStyle;
  
  // LCD static mode flag
  lcdStaticMode = (currentTextStyle == 26);
  
  // Last saved text ব্যবহার করুন
  strcpy(newMessage, lastSavedText);
  
  // textstyle(27) এর জন্য + যোগ করুন
  if (currentTextStyle == 27) {
    int len = strlen(newMessage);
    if (len > 0 && newMessage[len-1] != '+') {
      if (len < sizeof(newMessage) - 1) {
        newMessage[len] = '+';
        newMessage[len + 1] = '\0';
      }
    }
  }
  
  newMessageAvailable = true;
  display.displayClear();
  display.getGraphicObject()->clear();
  display.displayReset();
  
  // Debug output
  Serial.print("RPT: Style #");
  Serial.print(sequenceIndex);
  Serial.print(" - textstyle(");
  Serial.print(currentStyle);
  Serial.print(") with text: ");
  Serial.println(newMessage);
  
  if (passwordEntered) {
    SerialBT.print("RPT: textstyle(");
    SerialBT.print(currentStyle);
    SerialBT.print(") ");
    SerialBT.println(newMessage);
  }
  
  // ✅ পরের বার জন্য index বাড়াবেন না এখানে
  // sequenceIndex++; // ❌ এটা RPT বাটনেই হবে
}


void saveLastTextToEEPROM() {
  int addr = EEPROM_LAST_TEXT;
  for (int i = 0; i < strlen(lastSavedText); i++) {
    EEPROM.write(addr + i, lastSavedText[i]);
  }
  EEPROM.write(addr + strlen(lastSavedText), '\0'); // Null terminator
  EEPROM.commit();
  Serial.print("Text saved to EEPROM: ");
  Serial.println(lastSavedText);
}

void loadLastTextFromEEPROM() {
  int addr = EEPROM_LAST_TEXT;
  int i = 0;
  char c;
  
  do {
    c = EEPROM.read(addr + i);
    if (c != '\0' && c != 255) {
      lastSavedText[i] = c;
      i++;
    }
  } while (c != '\0' && c != 255 && i < 99);
  
  lastSavedText[i] = '\0';
  
  if (strlen(lastSavedText) == 0) {
    strcpy(lastSavedText, "HELLO"); // Default text
  }
  
  Serial.print("Loaded text from EEPROM: ");
  Serial.println(lastSavedText);
}





void saveExamToEEPROM()
{
  EEPROM.write(EEPROM_EXAM_START_H, examStartHour);
  EEPROM.write(EEPROM_EXAM_START_M, examStartMin);
  EEPROM.write(EEPROM_EXAM_END_H, examEndHour);
  EEPROM.write(EEPROM_EXAM_END_M, examEndMin);
  EEPROM.write(EEPROM_EXAM_ENABLED, examEnabled ? 1 : 0);
  EEPROM.write(EEPROM_EXAM_STARTED, examStarted ? 1 : 0);
  EEPROM.write(EEPROM_EXAM_MAGIC, EXAM_MAGIC_NUM);
  EEPROM.commit();
  beep(BEEP_BUTTON_FREQ, 50);
}

void loadExamFromEEPROM()
{
  if (EEPROM.read(EEPROM_EXAM_MAGIC) == EXAM_MAGIC_NUM)
  {
    examStartHour = EEPROM.read(EEPROM_EXAM_START_H);
    examStartMin = EEPROM.read(EEPROM_EXAM_START_M);
    examEndHour = EEPROM.read(EEPROM_EXAM_END_H);
    examEndMin = EEPROM.read(EEPROM_EXAM_END_M);
    examEnabled = EEPROM.read(EEPROM_EXAM_ENABLED) == 1;
    examStarted = EEPROM.read(EEPROM_EXAM_STARTED) == 1;
    // Validate
    if (examStartHour > 23)
      examStartHour = 0;
    if (examStartMin > 59)
      examStartMin = 0;
    if (examEndHour > 23)
      examEndHour = 0;
    if (examEndMin > 59)
      examEndMin = 0;
  }
}

// Function to process digit buffer and set value
void processDigitBuffer() {
  if (bufferIndex == 0) return;
  
  // Convert buffer to number
  int value = atoi(digitBuffer);
  
  Serial.print("Processing digit buffer: '");
  Serial.print(digitBuffer);
  Serial.print("' -> Value: ");
  Serial.println(value);
  
  bool valueChanged = false;
  bool validInput = false;
  bool resetToZero = false; // New flag
  
  // Apply based on current mode with VALIDATION
  switch(mode) {
    case 3: // Alarm hour setting (1-12)
      if (value >= 1 && value <= 12) {
        alarmHour12 = value;
        valueChanged = true;
        validInput = true;
        Serial.print("✓ Alarm hour set to: ");
        Serial.println(alarmHour12);
      } else {
        // INVALID: Reset to 12 (default)
        alarmHour12 = 12; // 12 as default instead of 00
        valueChanged = true;
        validInput = false;
        resetToZero = true;
        Serial.print("✗ Invalid alarm hour: ");
        Serial.print(value);
        Serial.println(" → Reset to 12");
      }
      break;
      
    case 4: // Alarm minute setting (0-59)
      if (value >= 0 && value <= 59) {
        alarmMinute = value;
        valueChanged = true;
        validInput = true;
        Serial.print("✓ Alarm minute set to: ");
        Serial.println(alarmMinute);
      } else {
        // INVALID: Reset to 00
        alarmMinute = 0;
        valueChanged = true;
        validInput = false;
        resetToZero = true;
        Serial.print("✗ Invalid alarm minute: ");
        Serial.print(value);
        Serial.println(" → Reset to 00");
      }
      break;
      
    case 6: // Timer hour setting (0-23)
      if (value >= 0 && value <= 23) {
        stopwatchHours = value;
        valueChanged = true;
        validInput = true;
        Serial.print("✓ Timer hour set to: ");
        Serial.println(stopwatchHours);
      } else {
        // INVALID: Reset to 00
        stopwatchHours = 0;
        valueChanged = true;
        validInput = false;
        resetToZero = true;
        Serial.print("✗ Invalid timer hour: ");
        Serial.print(value);
        Serial.println(" → Reset to 00");
      }
      break;
      
    case 7: // Timer minute setting (0-59)
      if (value >= 0 && value <= 59) {
        stopwatchMinutes = value;
        valueChanged = true;
        validInput = true;
        Serial.print("✓ Timer minute set to: ");
        Serial.println(stopwatchMinutes);
      } else {
        // INVALID: Reset to 00
        stopwatchMinutes = 0;
        valueChanged = true;
        validInput = false;
        resetToZero = true;
        Serial.print("✗ Invalid timer minute: ");
        Serial.print(value);
        Serial.println(" → Reset to 00");
      }
      break;
      
    case 8: // Timer second setting (0-59)
      if (value >= 0 && value <= 59) {
        stopwatchSeconds = value;
        valueChanged = true;
        validInput = true;
        Serial.print("✓ Timer second set to: ");
        Serial.println(stopwatchSeconds);
      } else {
        // INVALID: Reset to 00
        stopwatchSeconds = 0;
        valueChanged = true;
        validInput = false;
        resetToZero = true;
        Serial.print("✗ Invalid timer second: ");
        Serial.print(value);
        Serial.println(" → Reset to 00");
      }
      break;
      
    case 14: // Exam start hour (0-23)
      if (value >= 0 && value <= 23) {
        examStartHour = value;
        valueChanged = true;
        validInput = true;
        Serial.print("✓ Exam start hour set to: ");
        Serial.println(examStartHour);
      } else {
        // INVALID: Reset to 00
        examStartHour = 0;
        valueChanged = true;
        validInput = false;
        resetToZero = true;
        Serial.print("✗ Invalid exam start hour: ");
        Serial.print(value);
        Serial.println(" → Reset to 00");
      }
      break;
      
    case 15: // Exam start minute (0-59)
      if (value >= 0 && value <= 59) {
        examStartMin = value;
        valueChanged = true;
        validInput = true;
        Serial.print("✓ Exam start minute set to: ");
        Serial.println(examStartMin);
      } else {
        // INVALID: Reset to 00
        examStartMin = 0;
        valueChanged = true;
        validInput = false;
        resetToZero = true;
        Serial.print("✗ Invalid exam start minute: ");
        Serial.print(value);
        Serial.println(" → Reset to 00");
      }
      break;
      
    case 16: // Exam end hour (0-23)
      if (value >= 0 && value <= 23) {
        examEndHour = value;
        valueChanged = true;
        validInput = true;
        Serial.print("✓ Exam end hour set to: ");
        Serial.println(examEndHour);
      } else {
        // INVALID: Reset to 00
        examEndHour = 0;
        valueChanged = true;
        validInput = false;
        resetToZero = true;
        Serial.print("✗ Invalid exam end hour: ");
        Serial.print(value);
        Serial.println(" → Reset to 00");
      }
      break;
      
    case 17: // Exam end minute (0-59)
      if (value >= 0 && value <= 59) {
        examEndMin = value;
        valueChanged = true;
        validInput = true;
        Serial.print("✓ Exam end minute set to: ");
        Serial.println(examEndMin);
      } else {
        // INVALID: Reset to 00
        examEndMin = 0;
        valueChanged = true;
        validInput = false;
        resetToZero = true;
        Serial.print("✗ Invalid exam end minute: ");
        Serial.print(value);
        Serial.println(" → Reset to 00");
      }
      break;
  }
  
  // Reset buffer
  bufferIndex = 0;
  digitBuffer[0] = 0;
  digitBuffer[1] = 0;
  
  // Handle valid vs invalid input
  if (validInput && valueChanged) {
    // VALID INPUT - Update display
    displayNeedsUpdate = true;
    updateTextDisplay(); // Update display with new value
    display.displayAnimate();
    
    // Play confirmation beep (short-short-long)
    // beep(BEEP_BUTTON_FREQ, 50);
    // delay(80);
    // beep(BEEP_BUTTON_FREQ, 50);
    // delay(80);
    beep(BEEP_BUTTON_FREQ, 150);
    
  } else if (!validInput && resetToZero) {
    // INVALID INPUT - Reset to 00 with error beep
    displayNeedsUpdate = true;
    updateTextDisplay(); // Show 00 value
    
    // Play ERROR BEEP: 2700Hz frequency
    Serial.println("Playing 2700Hz error beep");
    beep(2700, 300); // 2700Hz, 300ms
    
    // Show "ERROR" message for 1.5 seconds
    // display.displayClear();
    // display.getGraphicObject()->clear();
    // // display.setTextAlignment(PA_CENTER);
    // // display.print("ERROR");
    // display.displayAnimate();
    delay(1500);
    
    // Return to setting mode with reset value
    displayNeedsUpdate = true;
    updateTextDisplay();
    
    // Optional: Show reset value message
    delay(500);
  }
}

// Also update the showDigitBuffer function
void showDigitBuffer() {
  if (bufferIndex == 0) return;
  
  // Create a temporary string to show current buffer
  char tempBuffer[10];
  
  // Copy current buffer digits
  strncpy(tempBuffer, digitBuffer, bufferIndex);
  tempBuffer[bufferIndex] = '\0'; // Null terminate
  
  // Convert to integer
  int currentValue = atoi(tempBuffer);
  
  // Format with leading zero if single digit
  char displayText[20];
  
  // Show different text based on mode with VALIDATION HINT
  switch(mode) {
    case 3: // Alarm hour (1-12)
      if (currentValue >= 0 && currentValue <= 12) {
        snprintf(displayText, sizeof(displayText), "Hour:%02d", currentValue);
      } 
      break;
    case 4: // Alarm minute (0-59)
      if (currentValue >= 0 && currentValue <= 59) {
        snprintf(displayText, sizeof(displayText), "Min:%02d", currentValue);
      } 
      break;
    case 6: // Timer hour (0-23)
      if (currentValue >= 0 && currentValue <= 23) {
        snprintf(displayText, sizeof(displayText), "Hour:%02d", currentValue);
      } 
      break;
    case 7: // Timer minute (0-59)
      if (currentValue >= 0 && currentValue <= 59) {
        snprintf(displayText, sizeof(displayText), "Min:%02d", currentValue);
      } 
      break;
    case 8: // Timer second (0-59)
      if (currentValue >= 0 && currentValue <= 59) {
        snprintf(displayText, sizeof(displayText), "Sec:%02d", currentValue);
      } 
      break;
    case 14: // Exam start hour (0-23)
      if (currentValue >= 0 && currentValue <= 23) {
        snprintf(displayText, sizeof(displayText), "Srt-H:%02d OK", currentValue);
      } 
      break;
    case 15: // Exam start minute (0-59)
      if (currentValue >= 0 && currentValue <= 59) {
        snprintf(displayText, sizeof(displayText), "Srt-Min:%02d OK", currentValue);
      } 
      break;
    case 16: // Exam end hour (0-23)
      if (currentValue >= 0 && currentValue <= 23) {
        snprintf(displayText, sizeof(displayText), "End-H:%02d OK", currentValue);
      } 
      break;
    case 17: // Exam end minute (0-59)
      if (currentValue >= 0 && currentValue <= 59) {
        snprintf(displayText, sizeof(displayText), "End-Min:%02d OK", currentValue);
      } 
      break;
    default:
      return; // Not in a setting mode
  }
  
  // Clear and show text immediately with validation indicator
  display.displayClear();
  display.getGraphicObject()->clear();
  display.setTextAlignment(PA_CENTER);
  display.print(displayText);
  display.displayAnimate(); // Force immediate update
  
  Serial.print("Displaying buffer: ");
  Serial.println(displayText);
}












// ========== NEW FUNCTIONS FOR IR DIGIT INPUT ==========

// Function to show current digit buffer on display
// void showDigitBuffer() {
//   if (bufferIndex == 0) return;
  
//   // Create a temporary string to show current buffer
//   char tempBuffer[10];
  
//   // Copy current buffer digits
//   strncpy(tempBuffer, digitBuffer, bufferIndex);
//   tempBuffer[bufferIndex] = '\0'; // Null terminate
  
//   // Convert to integer
//   int currentValue = atoi(tempBuffer);
  
//   // Format with leading zero if single digit
//   char displayText[20];
  
//   // Show different text based on mode
//   switch(mode) {
//     case 3: // Alarm hour
//       snprintf(displayText, sizeof(displayText), "Hour: %02d", currentValue);
//       break;
//     case 4: // Alarm minute
//       snprintf(displayText, sizeof(displayText), "Min: %02d", currentValue);
//       break;
//     case 6: // Timer hour
//       snprintf(displayText, sizeof(displayText), "Hour: %02d", currentValue);
//       break;
//     case 7: // Timer minute
//       snprintf(displayText, sizeof(displayText), "Min: %02d", currentValue);
//       break;
//     case 8: // Timer second
//       snprintf(displayText, sizeof(displayText), "Sec: %02d", currentValue);
//       break;
//     case 14: // Exam start hour
//       snprintf(displayText, sizeof(displayText), "Srt-H: %02d", currentValue);
//       break;
//     case 15: // Exam start minute
//       snprintf(displayText, sizeof(displayText), "Srt-M: %02d", currentValue);
//       break;
//     case 16: // Exam end hour
//       snprintf(displayText, sizeof(displayText), "End-H: %02d", currentValue);
//       break;
//     case 17: // Exam end minute
//       snprintf(displayText, sizeof(displayText), "End-M: %02d", currentValue);
//       break;
//     default:
//       return; // Not in a setting mode
//   }
  
//   // Clear and show text immediately
//   display.displayClear();
//   display.getGraphicObject()->clear();
//   display.setTextAlignment(PA_CENTER);
//   display.print(displayText);
//   display.displayAnimate(); // Force immediate update
  
//   Serial.print("Displaying buffer: ");
//   Serial.println(displayText);
// }

// Function to process digit buffer and set value
// void processDigitBuffer() {
//   if (bufferIndex == 0) return;
  
//   // Convert buffer to number
//   int value = atoi(digitBuffer);
  
//   Serial.print("Processing digit buffer: '");
//   Serial.print(digitBuffer);
//   Serial.print("' -> Value: ");
//   Serial.println(value);
  
//   bool valueChanged = false;
  
//   // Apply based on current mode
//   switch(mode) {
//     case 3: // Alarm hour setting
//       if (value >= 1 && value <= 12) {
//         alarmHour12 = value;
//         valueChanged = true;
//         Serial.print("✓ Alarm hour set to: ");
//         Serial.println(alarmHour12);
//       } else {
//         Serial.print("✗ Invalid alarm hour: ");
//         Serial.println(value);
//       }
//       break;
      
//     case 4: // Alarm minute setting
//       if (value >= 0 && value <= 59) {
//         alarmMinute = value;
//         valueChanged = true;
//         Serial.print("✓ Alarm minute set to: ");
//         Serial.println(alarmMinute);
//       }
//       break;
      
//     case 6: // Timer hour setting
//       if (value >= 0 && value <= 23) {
//         stopwatchHours = value;
//         valueChanged = true;
//         Serial.print("✓ Timer hour set to: ");
//         Serial.println(stopwatchHours);
//       }
//       break;
      
//     case 7: // Timer minute setting
//       if (value >= 0 && value <= 59) {
//         stopwatchMinutes = value;
//         valueChanged = true;
//         Serial.print("✓ Timer minute set to: ");
//         Serial.println(stopwatchMinutes);
//       }
//       break;
      
//     case 8: // Timer second setting
//       if (value >= 0 && value <= 59) {
//         stopwatchSeconds = value;
//         valueChanged = true;
//         Serial.print("✓ Timer second set to: ");
//         Serial.println(stopwatchSeconds);
//       }
//       break;
      
//     case 14: // Exam start hour
//       if (value >= 0 && value <= 23) {
//         examStartHour = value;
//         valueChanged = true;
//         Serial.print("✓ Exam start hour set to: ");
//         Serial.println(examStartHour);
//       }
//       break;
      
//     case 15: // Exam start minute
//       if (value >= 0 && value <= 59) {
//         examStartMin = value;
//         valueChanged = true;
//         Serial.print("✓ Exam start minute set to: ");
//         Serial.println(examStartMin);
//       }
//       break;
      
//     case 16: // Exam end hour
//       if (value >= 0 && value <= 23) {
//         examEndHour = value;
//         valueChanged = true;
//         Serial.print("✓ Exam end hour set to: ");
//         Serial.println(examEndHour);
//       }
//       break;
      
//     case 17: // Exam end minute
//       if (value >= 0 && value <= 59) {
//         examEndMin = value;
//         valueChanged = true;
//         Serial.print("✓ Exam end minute set to: ");
//         Serial.println(examEndMin);
//       }
//       break;
//   }
  
//   // Reset buffer
//   bufferIndex = 0;
//   digitBuffer[0] = 0;
//   digitBuffer[1] = 0;
  
//   // IMMEDIATELY UPDATE DISPLAY
//   if (valueChanged) {
//     displayNeedsUpdate = true;
//     updateTextDisplay(); // সরাসরি ডিসপ্লে আপডেট করুন
//     display.displayAnimate(); // ডিসপ্লে রিফ্রেশ করুন
//   }
  
//   // Play confirmation beep
//   beep(BEEP_BUTTON_FREQ, 100);
// }

// Function to activate animation
// Function to activate animation
void activateAnimation(uint8_t styleNumber, const char* animationName) {
  daftPunkMode = false;
  specificAnimationMode = true;
  textEffectMode = false;
  clockMode = false;
  styleModeActive = true;
  specificAnimation = styleNumber;
  restartAnim = true;
  resetMatrix();
  
  // Reset to default speed for this animation
  currentGlobalSpeed = 0; // 0 means use default speed
  
  uint16_t defaultSpeed = defaultStyleSpeeds[styleNumber];
  uint16_t actualSpeed = getEffectiveSpeed();
  
  Serial.print(animationName);
  Serial.print(" Activated via IR - Default Speed: ");
  Serial.print(defaultSpeed);
  Serial.print("ms, Current Speed: ");
  Serial.print(actualSpeed);
  Serial.println("ms");
  
  if (passwordEntered) {
    SerialBT.print(animationName);
    SerialBT.print(" Activated via IR - Default Speed: ");
    SerialBT.print(defaultSpeed);
    SerialBT.print("ms, Current Speed: ");
    SerialBT.print(actualSpeed);
    SerialBT.println("ms");
  }
  
  // Play confirmation beep
  beep(BEEP_BUTTON_FREQ, 100);
}

// Handle IR digit button press
void handleIRDigit(uint8_t digit) {
  Serial.print("IR Digit pressed: ");
  Serial.println(digit);
  
  unsigned long currentTime = millis();
  
  // Check if we're in a setting mode
  bool inSettingMode = false;
  
  // Check current mode
  if (mode >= 3 && mode <= 8 || mode >= 14 && mode <= 17) {
    inSettingMode = true;
  }
  
  // Check if style mode is active (but not setting modes)
  if (styleModeActive && !inSettingMode) {
    inSettingMode = false;
  }
  
  if (inSettingMode) {
    // IN SETTING MODE - Handle time setting with digit buffer
    
    // Check if this is FIRST digit after timeout
    static bool firstDigitAfterTimeout = true;
    
    if (currentTime - lastDigitTime > DIGIT_TIMEOUT) {
      bufferIndex = 0;
      digitBuffer[0] = 0;
      digitBuffer[1] = 0;
      firstDigitAfterTimeout = true;
    } else {
      firstDigitAfterTimeout = false;
    }
    
    lastDigitTime = currentTime;
    
    // Store digit in buffer
    if (bufferIndex < 2) {
      digitBuffer[bufferIndex] = digit + '0'; // Convert to char
      bufferIndex++;
      
      // Play beep for each digit
      beep(BEEP_BUTTON_FREQ, 30);
      
      // IMMEDIATELY SHOW ON DISPLAY
      showDigitBuffer();
    }
    
    // If buffer is full (2 digits), process immediately
    if (bufferIndex == 2) {
      // Small delay for user to see both digits
      delay(50);
      processDigitBuffer();
      firstDigitAfterTimeout = true;
    }
    
  } else {
    // NOT in setting mode - Activate animations
    if (styleModeActive) {
      resetMatrix();
    }
    
    switch(digit) {
      case 0: activateAnimation(10, "🌊 Sinewave"); break;
      case 1: activateAnimation(11, "🧹 Wiper Effect"); break;
      case 2: activateAnimation(2, "🔊 Sound Spectrum 1"); break;
      case 3: activateAnimation(3, "🔊 Sound Spectrum 2"); break;
      case 4: activateAnimation(4, "❤️ Hearts"); break;
      case 5: activateAnimation(13, "👻 Pacman Game"); break;
      case 6: activateAnimation(18, "👾 Space Invader"); break;
      case 7: activateAnimation(20, "👀 Eyes Animation"); break;
      case 8: activateAnimation(8, "📊 Midline 2"); break;
      case 9: activateAnimation(9, "💓 Heartbeat"); break;
    }
  }
}


void saveGlobalSettingsToEEPROM()
{
  EEPROM.write(EEPROM_GLOBAL_BRIGHTNESS, currentGlobalBrightness);
  EEPROM.put(EEPROM_GLOBAL_SPEED, currentGlobalSpeed);
  EEPROM.commit();
}

void loadGlobalSettingsFromEEPROM()
{
  currentGlobalBrightness = EEPROM.read(EEPROM_GLOBAL_BRIGHTNESS);
  if (currentGlobalBrightness > 15) currentGlobalBrightness = 3;
  
  EEPROM.get(EEPROM_GLOBAL_SPEED, currentGlobalSpeed);
}

// NEW: Save clock off status to EEPROM
void saveClockOffStatus()
{
  EEPROM.put(EEPROM_CLOCK_OFF_UNTIL, clockOffUntil);
  EEPROM.commit();
}

// NEW: Load clock off status from EEPROM
void loadClockOffStatus()
{
  EEPROM.get(EEPROM_CLOCK_OFF_UNTIL, clockOffUntil);
  // Check if clockOffUntil is in the past
  if (clockOffUntil > 0 && clockOffUntil < (unsigned long)now.unixtime()) {
    clockOffUntil = 0; // Reset if time has passed
    saveClockOffStatus();
  }
}


// ========== EEPROM FUNCTIONS ==========
void saveHourFormatToEEPROM()
{
  EEPROM.write(EEPROM_HOUR_FORMAT, use12HourFormat ? 1 : 0);
  EEPROM.commit();
  
  Serial.print("Hour format saved to EEPROM: ");
  Serial.println(use12HourFormat ? "12-hour" : "24-hour");
}

// NEW: Load hour format from EEPROM
void loadHourFormatFromEEPROM()
{
  // Check if valid data exists in EEPROM
  uint8_t savedFormat = EEPROM.read(EEPROM_HOUR_FORMAT);
  
  if (savedFormat == 0 || savedFormat == 1) {
    // EEPROM থেকে valid data পাওয়া গেছে
    use12HourFormat = (savedFormat == 1);
    
    Serial.print("Hour format loaded from EEPROM: ");
    Serial.println(use12HourFormat ? "12-hour" : "24-hour");
  } else {
    // EEPROM-এ valid data নেই (প্রথমবার চালু)
    // Switch এর বর্তমান অবস্থা check করুন
    bool switchState = digitalRead(HOUR_FORMAT_SWITCH_PIN);
    use12HourFormat = !switchState; // LOW = ON (12-hour), HIGH = OFF (24-hour)
    
    // EEPROM-এ save করুন যাতে পরের বার load করতে পারে
    saveHourFormatToEEPROM();
    
    Serial.print("Using switch default format: ");
    Serial.print(use12HourFormat ? "12-hour" : "24-hour");
    Serial.print(" (Switch is ");
    Serial.print(switchState ? "OFF" : "ON");
    Serial.println(")");
  }
}

// ========== PASSWORD FUNCTIONS ==========
// NEW: Save password to EEPROM
void savePasswordToEEPROM()
{
  // Save password with null terminator
  for (int i = 0; i < MAX_PASSWORD_LENGTH; i++)
  {
    EEPROM.write(EEPROM_PASSWORD + i, storedPassword[i]);
    if (storedPassword[i] == '\0')
      break;
  }
  EEPROM.write(EEPROM_PASSWORD_MAGIC, PASSWORD_MAGIC);
  EEPROM.commit();
}

// NEW: Load password from EEPROM
void loadPasswordFromEEPROM()
{
  if (EEPROM.read(EEPROM_PASSWORD_MAGIC) == PASSWORD_MAGIC)
  {
    for (int i = 0; i < MAX_PASSWORD_LENGTH; i++)
    {
      storedPassword[i] = EEPROM.read(EEPROM_PASSWORD + i);
      if (storedPassword[i] == '\0')
        break;
    }
    storedPassword[MAX_PASSWORD_LENGTH] = '\0'; // Ensure null termination
  }
  else
  {
    // Use default password
    strcpy(storedPassword, DEFAULT_PASSWORD);
    savePasswordToEEPROM();
  }
}

// NEW: Start password change process
// NEW: Start password change process
void startPasswordChangeProcess() {
  passwordChangeState = PASSWORD_CHANGE_VERIFYING;
  SerialBT.println("\n🔐 PASSWORD CHANGE REQUESTED");
  SerialBT.println("Please enter your CURRENT password to verify:");
  Serial.println("Password change process started - asking for current password");
}

// ========== UTILITY FUNCTIONS ==========
void beep(uint16_t freq, uint16_t dur)
{
  if (!buzzerEnabled)
    return; // Check software buzzer enable
  tone(BUZZER_PIN, freq, dur);
  beepStartTime = millis();
  beepDuration = dur;
  beepActive = true;
  continuousBeep = false;
}

void beepBTCommand()
{
  // Special beep for Bluetooth commands
  beep(BEEP_BT_COMMAND_FREQ, 100);
}

void longBeep(uint16_t freq)
{
  if (!buzzerEnabled)
    return; // Check software buzzer enable
  tone(BUZZER_PIN, freq);
  beepStartTime = millis();
  beepActive = true;
  continuousBeep = true;
  beepDuration = 0;
}

void stopBuzzer()
{
  noTone(BUZZER_PIN);
  beepActive = false;
  continuousBeep = false;
}

void updateBuzzer()
{
  if (beepActive && !continuousBeep && beepDuration > 0 && (millis() - beepStartTime >= beepDuration))
  {
    stopBuzzer();
  }
}

bool isBeepSwitchOn()
{
  return digitalRead(BEEP_SWITCH_PIN) == LOW;
}

// Read temperature from DS3231
void readTemperature()
{
  if (millis() - lastTempRead >= TEMP_READ_INTERVAL)
  {
    lastTempRead = millis();
    temperature = rtc.getTemperature();
  }
}

// Precise time update with switch-controlled beep
// Precise time update with switch-controlled beep
// Precise time update with switch-controlled beep
void updateTimeWithPreciseBeep()
{
  static uint8_t lastRTCSecond = 255;
  static uint8_t lastBrightnessHour = 255;
  static bool lastSwitchState = digitalRead(HOUR_FORMAT_SWITCH_PIN); // Track switch state
  static unsigned long lastSaveTime = 0;
  static bool formatChanged = false;
  
  now = rtc.now();
  uint8_t currentSecond = now.second();
  uint8_t currentHour = now.hour();

  // 👇 নতুন সুইচের অবস্থা চেক করুন (with debouncing)
  bool currentSwitchState = digitalRead(HOUR_FORMAT_SWITCH_PIN);
  
  // Debouncing: wait for stable state
  static unsigned long lastDebounceTime = 0;
  static bool lastStableState = lastSwitchState;
  
  if (currentSwitchState != lastStableState) {
    lastDebounceTime = millis();
  }
  
  if ((millis() - lastDebounceTime) > 50) { // 50ms debounce delay
    // Switch state is stable
    if (currentSwitchState != lastSwitchState) {
      lastSwitchState = currentSwitchState;
      use12HourFormat = !currentSwitchState; // LOW = ON (12-hour), HIGH = OFF (24-hour)
      initialDraw = true; // Redraw display with new format
      displayNeedsUpdate = true;
      formatChanged = true;
      lastSaveTime = millis();
      
      // Debug output
      Serial.print("Time format changed to: ");
      Serial.println(use12HourFormat ? "12-hour" : "24-hour");
      
      // Bluetooth-এও জানান
      if (passwordEntered) {
        SerialBT.print("Time format changed to: ");
        SerialBT.println(use12HourFormat ? "12-hour" : "24-hour");
      }
      
      // Short beep to indicate change
      beep(BEEP_BUTTON_FREQ, 100);
    }
  }
  
  lastStableState = currentSwitchState;
  
  // 👇 Format changed হলে EEPROM-এ save করুন (with delay to prevent frequent writes)
  if (formatChanged && (millis() - lastSaveTime > 2000)) {
    saveHourFormatToEEPROM();
    formatChanged = false;
    Serial.println("Hour format saved to EEPROM");
  }

  if (currentSecond != lastRTCSecond)
  {
    lastRTCSecond = currentSecond;
    colonState = !colonState;

    // Switch-controlled beep at second change (only in default mode)
    if (mode == 0 && !examEnabled && !styleModeActive && !clockOff && isBeepSwitchOn() && currentSecond != lastSecondBeeped)
    {
      lastSecondBeeped = currentSecond;
      if (currentHour >= 21 || currentHour < 6)
      {
        beep(BEEP_NIGHT_FREQ, 30);
      }
      else
      {
        beep(BEEP_SECOND_FREQ, 60);
      }
    }

    // Read temperature periodically
    readTemperature();
  }

  // Brightness control
  if (currentHour != lastBrightnessHour)
  {
    lastBrightnessHour = currentHour;
    if (currentHour >= 6 && currentHour < 21)
    {
      display.setIntensity(DAY_BRIGHTNESS);
    }
    else
    {
      display.setIntensity(NIGHT_BRIGHTNESS);
    }
  }
}

// NEW: Check if clock off timeout has expired
void checkClockOffTimeout()
{
  if (clockOff && clockOffUntil > 0) {
    unsigned long currentTime = now.unixtime();
    if (currentTime >= clockOffUntil) {
      // Time's up! Turn clock back on
      clockOff = false;
      clockOffUntil = 0;
      saveClockOffStatus();
      resetToClockMode();
      
      Serial.println("Clock turned back on automatically");
      SerialBT.println("Clock turned back on automatically");
      
      // Beep to indicate clock is back on
      beepBTCommand();
    }
  }
}

// NEW: Check if password is entered and valid
bool checkPassword()
{
  return passwordEntered;
}

// NEW: Ask for password via Bluetooth
void askForPassword()
{
  if (!passwordAsked && !passwordEntered)
  {
    passwordAsked = true;
    SerialBT.println("\n🔒 ENTER YOUR PASSWORD:");
    SerialBT.println("Type your password and press Enter");
    Serial.println("Password authentication required");
  }
}

// NEW: Process password input
void processPassword(const String& input)
{
  if (passwordEntered)
    return;
    
  // Check for cooldown period
  if (passwordAttempts >= MAX_PASSWORD_ATTEMPTS)
  {
    if (millis() - lastPasswordAttempt < PASSWORD_COOLDOWN)
    {
      unsigned long remaining = (PASSWORD_COOLDOWN - (millis() - lastPasswordAttempt)) / 1000;
      SerialBT.print("⏰ Too many failed attempts. Please wait ");
      SerialBT.print(remaining);
      SerialBT.println(" seconds.");
      return;
    }
    else
    {
      // Reset attempts after cooldown
      passwordAttempts = 0;
    }
  }
  
  if (input == storedPassword)
  {
    passwordEntered = true;
    passwordAsked = false;
    passwordAttempts = 0;
    
    // Send welcome message with emojis
    SerialBT.println("\n✅ WELCOME SIR! 👋😊");
    SerialBT.println("✨ Authentication successful!");
    SerialBT.println("🎮 All Bluetooth commands are now available.");
    SerialBT.println("📋 Type 'help' to see available commands.");
    SerialBT.println("🔐 Type 'passwordchange' to change your password.");
    
    Serial.println("Password authentication successful");
    
    // Beep for successful authentication
    beepBTCommand();
    delay(100);
    beepBTCommand();
  }
  else
  {
    passwordAttempts++;
    lastPasswordAttempt = millis();
    
    if (passwordAttempts >= MAX_PASSWORD_ATTEMPTS)
    {
      SerialBT.println("\n❌ WRONG PASSWORD. TRY AGAIN 🔐");
      SerialBT.println("⚠️ Too many failed attempts!");
      SerialBT.println("⏰ Please wait 30 seconds before trying again.");
      SerialBT.print("🔒 Attempts: ");
      SerialBT.println(passwordAttempts);
    }
    else
    {
      SerialBT.println("\n❌ WRONG PASSWORD. TRY AGAIN 🔐");
      SerialBT.print("🔒 Attempts: ");
      SerialBT.print(passwordAttempts);
      SerialBT.print("/");
      SerialBT.println(MAX_PASSWORD_ATTEMPTS);
    }
    
    Serial.print("Failed password attempt. Total attempts: ");
    Serial.println(passwordAttempts);
  }
}

// NEW: Process password change
// NEW: Process password change
void processPasswordChange(const String& input)
{
  switch (passwordChangeState) {
    case PASSWORD_CHANGE_REQUESTED:
      // User typed "passwordchange" - সরাসরি current password চাইবে
      passwordChangeState = PASSWORD_CHANGE_VERIFYING;
      SerialBT.println("\n🔐 PASSWORD CHANGE REQUESTED");
      SerialBT.println("Please enter your CURRENT password to verify:");
      Serial.println("Password change process started");
      break;
      
    case PASSWORD_CHANGE_VERIFYING:
      // Verify current password
      if (input == storedPassword) {
        passwordAttempts = 0; // Reset attempts
        passwordChangeState = PASSWORD_CHANGE_NEW_PASSWORD;
        SerialBT.println("✅ Current password verified!");
        SerialBT.println("\n📝 Now enter your NEW password:");
        SerialBT.println("(Min 4 characters, Max 20 characters)");
      } else {
        passwordAttempts++;
        lastPasswordAttempt = millis();
        
        if (passwordAttempts >= MAX_PASSWORD_ATTEMPTS) {
          SerialBT.println("\n❌ WRONG PASSWORD!");
          SerialBT.println("⚠️ Too many failed attempts!");
          SerialBT.println("⏰ Please wait 30 seconds before trying again.");
          passwordChangeState = PASSWORD_CHANGE_NONE;
          
          // 30 second cooldown
          delay(30000);
        } else {
          SerialBT.println("\n❌ WRONG PASSWORD!");
          SerialBT.print("🔒 Attempts: ");
          SerialBT.print(passwordAttempts);
          SerialBT.print("/");
          SerialBT.println(MAX_PASSWORD_ATTEMPTS);
          SerialBT.println("Please enter your CURRENT password again:");
        }
      }
      break;
      
    case PASSWORD_CHANGE_NEW_PASSWORD:
      // Set new password
      if (input.length() >= 4 && input.length() <= MAX_PASSWORD_LENGTH) {
        strcpy(tempNewPassword, input.c_str());
        passwordChangeState = PASSWORD_CHANGE_CONFIRM;
        SerialBT.println("\n🔐 CONFIRM NEW PASSWORD:");
        SerialBT.println("Please enter the new password again to confirm:");
      } else {
        SerialBT.println("\n❌ INVALID PASSWORD!");
        SerialBT.println("Password must be 4-20 characters long.");
        SerialBT.println("Please enter your NEW password again:");
      }
      break;
      
    case PASSWORD_CHANGE_CONFIRM:
      // Confirm new password
      if (input == tempNewPassword) {
        // Save new password
        strcpy(storedPassword, tempNewPassword);
        savePasswordToEEPROM();
        
        SerialBT.println("\n✅ PASSWORD CHANGED SUCCESSFULLY!");
        SerialBT.println("✨ Your new password has been saved.");
        SerialBT.println("🔒 Please remember your new password.");
        
        // Beep confirmation
        beepBTCommand();
        delay(200);
        beepBTCommand();
        delay(200);
        beepBTCommand();
        
        passwordChangeState = PASSWORD_CHANGE_COMPLETE;
        
        Serial.print("Password changed to: ");
        Serial.println(storedPassword);
      } else {
        SerialBT.println("\n❌ PASSWORDS DO NOT MATCH!");
        SerialBT.println("Password change process cancelled.");
        SerialBT.println("Type 'passwordchange' to try again.");
        passwordChangeState = PASSWORD_CHANGE_NONE;
      }
      break;
      
    case PASSWORD_CHANGE_COMPLETE:
      // Reset state
      passwordChangeState = PASSWORD_CHANGE_NONE;
      break;
      
    default:
      break;
  }
}

// Get effective speed for current mode
uint16_t getEffectiveSpeed() {
    // যদি user custom speed সেট করে থাকে (speed(XXX) দিয়ে)
    if (currentGlobalSpeed > 0) {
        return currentGlobalSpeed;
    }
    
    // Otherwise use default speed for current mode
    if (textEffectMode && currentTextStyle >= 1 && currentTextStyle <= 27) {
        return defaultTextStyleSpeeds[currentTextStyle];
    }
    
    if (specificAnimationMode && specificAnimation >= 0 && specificAnimation <= 20) {
        return defaultStyleSpeeds[specificAnimation];
    }
    
    if (daftPunkMode) {
        return defaultStyleSpeeds[1];
    }
    
    return defaultStyleSpeeds[0];
}

// Animation speed controller with dynamic update
uint32_t getAnimationDelay(uint16_t baseDelay) {
  uint16_t animSpeed = getEffectiveSpeed();
  return map(animSpeed, 10, 5000, baseDelay/2, baseDelay*2);
}

// Reset matrix for graphic animations
void resetMatrix() {
  display.displayClear();
  display.getGraphicObject()->clear();
  display.displayReset();
}

// ========== GRAPHIC ANIMATION IMPLEMENTATIONS ==========
// Midline Animation 1
bool graphicMidline1(bool bInit) {
  if (bInit) {
    resetMatrix();
    bInit = false;
  }
  
  display.getGraphicObject()->control(MD_MAX72XX::UPDATE, MD_MAX72XX::OFF);
  for (uint8_t j=0; j<MAX_DEVICES; j++) {
    display.getGraphicObject()->setRow(j, 3, 0xff);
    display.getGraphicObject()->setRow(j, 4, 0xff);
  }
  display.getGraphicObject()->control(MD_MAX72XX::UPDATE, MD_MAX72XX::ON);
  
  return(bInit);
}

// Midline Animation 2 - DYNAMIC SPEED
bool graphicMidline2(bool bInit) {
  static uint8_t idx = 0;
  static int8_t idOffs = 1;

  // ✅ শুধুমাত্র একবার চেক করুন
  if (bInit || speedChanged) {
    if (bInit) {
      resetMatrix();
      idx = 0;
      idOffs = 1;
    }
    bInit = false;
    speedChanged = false; // 🔹 RESET the flag
    Serial.println("Speed changed detected - resetting animation");
  }

  // ✅ শুধুমাত্র একবার time delay চেক করুন
  if (millis()-prevTimeAnim < getAnimationDelay(150)) return(bInit);
  prevTimeAnim = millis();

  // Animation logic
  display.getGraphicObject()->control(MD_MAX72XX::UPDATE, MD_MAX72XX::OFF);
  for (uint8_t j=0; j<MAX_DEVICES; j++) {
    display.getGraphicObject()->setRow(j, idx, 0x00);
    display.getGraphicObject()->setRow(j, 7-idx, 0x00);
  }
  idx += idOffs;
  if ((idx == 0) || (idx == 3)) idOffs = -idOffs;
  for (uint8_t j=0; j<MAX_DEVICES; j++) {
    display.getGraphicObject()->setRow(j, idx, 0xff);
    display.getGraphicObject()->setRow(j, 7-idx, 0xff);
  }
  display.getGraphicObject()->control(MD_MAX72XX::UPDATE, MD_MAX72XX::ON);
  return(bInit);
}

// Scanner Animation - DYNAMIC SPEED
bool graphicScanner(bool bInit) {
  const uint8_t width = 3;
  static uint8_t idx = 0;
  static int8_t idOffs = 1;

  if (bInit || speedChanged) {
    if (bInit) {
      resetMatrix();
      idx = 0;
      idOffs = 1;
    }
    bInit = false;
    speedChanged = false;
  }

  if (millis()-prevTimeAnim < getAnimationDelay(50)) return(bInit);
  prevTimeAnim = millis();

  display.getGraphicObject()->control(MD_MAX72XX::UPDATE, MD_MAX72XX::OFF);
  for (uint8_t i=0; i<width; i++) display.getGraphicObject()->setColumn(idx+i, 0);
  idx += idOffs;
  if ((idx == 0) || (idx + width == display.getGraphicObject()->getColumnCount())) idOffs = -idOffs;
  for (uint8_t i=0; i<width; i++) display.getGraphicObject()->setColumn(idx+i, 0xff);
  display.getGraphicObject()->control(MD_MAX72XX::UPDATE, MD_MAX72XX::ON);
  return(bInit);
}

// Random Pattern Animation - DYNAMIC SPEED
bool graphicRandom(bool bInit) {
  if (bInit || speedChanged) {
    if (bInit) {
      resetMatrix();
    }
    bInit = false;
    speedChanged = false;
  }

  if (millis()-prevTimeAnim < getAnimationDelay(150)) return(bInit);
  prevTimeAnim = millis();

  display.getGraphicObject()->control(MD_MAX72XX::UPDATE, MD_MAX72XX::OFF);
  for (uint8_t i=0; i<display.getGraphicObject()->getColumnCount(); i++)
    display.getGraphicObject()->setColumn(i, (uint8_t)random(255));
  display.getGraphicObject()->control(MD_MAX72XX::UPDATE, MD_MAX72XX::ON);
  return(bInit);
}

// Sound Spectrum Animation 1 - DYNAMIC SPEED
bool graphicSpectrum1(bool bInit) {
  if (bInit || speedChanged) {
    if (bInit) {
      resetMatrix();
    }
    bInit = false;
    speedChanged = false;
  }

  if (millis()-prevTimeAnim < getAnimationDelay(100)) return(bInit);
  prevTimeAnim = millis();

  display.getGraphicObject()->control(MD_MAX72XX::UPDATE, MD_MAX72XX::OFF);
  for (uint8_t i=0; i<MAX_DEVICES; i++) {
    uint8_t r = random(8);
    uint8_t cd = 0;
    for (uint8_t j=0; j<r; j++) cd |= (1 << j);
    for (uint8_t j=1; j<7; j++) display.getGraphicObject()->setColumn(i, j, ~cd);
  }
  display.getGraphicObject()->control(MD_MAX72XX::UPDATE, MD_MAX72XX::ON);
  return(bInit);
}

// Sound Spectrum Animation 2 - DYNAMIC SPEED
bool graphicSpectrum2(bool bInit) {
  if (bInit || speedChanged) {
    if (bInit) {
      resetMatrix();
    }
    bInit = false;
    speedChanged = false;
  }

  if (millis()-prevTimeAnim < getAnimationDelay(100)) return(bInit);
  prevTimeAnim = millis();

  display.getGraphicObject()->control(MD_MAX72XX::UPDATE, MD_MAX72XX::OFF);
  for (uint8_t i=0; i<display.getGraphicObject()->getColumnCount(); i++) {
    uint8_t r = random(8);
    uint8_t cd = 0;
    for (uint8_t j=0; j<r; j++) cd |= (1 << j);
    display.getGraphicObject()->setColumn(i, ~cd);
  }
  display.getGraphicObject()->control(MD_MAX72XX::UPDATE, MD_MAX72XX::ON);
  return(bInit);
}

// Heartbeat Animation - DYNAMIC SPEED
bool graphicHeartbeat(bool bInit) {
  #define BASELINE_ROW 4
  static uint8_t state;
  static uint8_t r, c;
  static bool bPoint;

  if (bInit || speedChanged) {
    if (bInit) {
      resetMatrix();
      state = 0;
      r = BASELINE_ROW;
      c = display.getGraphicObject()->getColumnCount()-1;
      bPoint = true;
    }
    bInit = false;
    speedChanged = false;
  }

  if (millis()-prevTimeAnim < getAnimationDelay(25)) return(bInit);
  prevTimeAnim = millis();

  display.getGraphicObject()->setPoint(r, c, bPoint);

  switch (state) {
    case 0:
      if (c == display.getGraphicObject()->getColumnCount()/2 + 8) state = 1;
      c--;
      break;
    case 1:
      if (r != 0) { r--; c--; } else state = 2;
      break;
    case 2:
      if (r != 7) { r++; c--; } else state = 3;
      break;
    case 3:
      if (r != BASELINE_ROW) { r--; c--; } else state = 4;
      break;
    case 4:
      if (c == 0) {
        c = display.getGraphicObject()->getColumnCount()-1;
        bPoint = !bPoint;
        state = 0;
      } else c--;
      break;
    default: state = 0;
  }
  return(bInit);
}

// Fade Animation - DYNAMIC SPEED
bool graphicFade(bool bInit) {
  static uint8_t intensity = 0;
  static int8_t iOffs = 1;

  if (bInit || speedChanged) {
    if (bInit) {
      resetMatrix();
      display.getGraphicObject()->control(MD_MAX72XX::INTENSITY, intensity);
      display.getGraphicObject()->control(MD_MAX72XX::UPDATE, MD_MAX72XX::OFF);
      for (uint8_t i=0; i<display.getGraphicObject()->getColumnCount(); i++) display.getGraphicObject()->setColumn(i, 0xff);
      display.getGraphicObject()->control(MD_MAX72XX::UPDATE, MD_MAX72XX::ON);
    }
    bInit = false;
    speedChanged = false;
  }

  if (millis()-prevTimeAnim < getAnimationDelay(80)) return(bInit);
  prevTimeAnim = millis();

  intensity += iOffs;
  if ((intensity == 0) || (intensity == currentGlobalBrightness)) iOffs = -iOffs;
  display.getGraphicObject()->control(MD_MAX72XX::INTENSITY, intensity);
  return(bInit);
}

// Hearts Animation - DYNAMIC SPEED
bool graphicHearts(bool bInit) {
  #define NUM_HEARTS 2
  const uint8_t heartFull[] = { 0x1c, 0x3e, 0x7e, 0xfc };
  const uint8_t heartEmpty[] = { 0x1c, 0x22, 0x42, 0x84 };
  const uint8_t offset = display.getGraphicObject()->getColumnCount()/(NUM_HEARTS+1);
  const uint8_t dataSize = sizeof(heartFull)/sizeof(heartFull[0]);
  static bool bEmpty;

  if (bInit || speedChanged) {
    if (bInit) {
      resetMatrix();
      bEmpty = true;
    }
    bInit = false;
    speedChanged = false;
  }

  if (millis()-prevTimeAnim < getAnimationDelay(500)) return(bInit);
  prevTimeAnim = millis();

  display.getGraphicObject()->control(MD_MAX72XX::UPDATE, MD_MAX72XX::OFF);
  for (uint8_t h=1; h<=NUM_HEARTS; h++) {
    for (uint8_t i=0; i<dataSize; i++) {
      display.getGraphicObject()->setColumn((h*offset)-dataSize+i, bEmpty ? heartEmpty[i] : heartFull[i]);
      display.getGraphicObject()->setColumn((h*offset)+dataSize-i-1, bEmpty ? heartEmpty[i] : heartFull[i]);
    }
  }
  display.getGraphicObject()->control(MD_MAX72XX::UPDATE, MD_MAX72XX::ON);
  bEmpty = !bEmpty;
  return(bInit);
}

// Bounce Ball Animation - DYNAMIC SPEED
bool graphicBounceBall(bool bInit) {
  static uint8_t idx = 0;
  static int8_t idOffs = 1;

  if (bInit || speedChanged) {
    if (bInit) {
      resetMatrix();
    }
    bInit = false;
    speedChanged = false;
  }

  if (millis()-prevTimeAnim < getAnimationDelay(50)) return(bInit);
  prevTimeAnim = millis();

  display.getGraphicObject()->control(MD_MAX72XX::UPDATE, MD_MAX72XX::OFF);
  display.getGraphicObject()->setColumn(idx, 0);
  display.getGraphicObject()->setColumn(idx+1, 0);
  idx += idOffs;
  if ((idx == 0) || (idx == display.getGraphicObject()->getColumnCount()-2)) idOffs = -idOffs;
  display.getGraphicObject()->setColumn(idx, 0x18);
  display.getGraphicObject()->setColumn(idx+1, 0x18);
  display.getGraphicObject()->control(MD_MAX72XX::UPDATE, MD_MAX72XX::ON);
  return(bInit);
}

// Wiper Animation - DYNAMIC SPEED
bool graphicWiper(bool bInit) {
  static uint8_t idx = 0;
  static int8_t idOffs = 1;

  if (bInit || speedChanged) {
    if (bInit) {
      resetMatrix();
    }
    bInit = false;
    speedChanged = false;
  }

  if (millis()-prevTimeAnim < getAnimationDelay(25)) return(bInit);
  prevTimeAnim = millis();

  display.getGraphicObject()->setColumn(idx, idOffs == 1 ? 0xff : 0);
  idx += idOffs;
  if ((idx == 0) || (idx == display.getGraphicObject()->getColumnCount())) idOffs = -idOffs;
  return(bInit);
}

// Scroller Animation - DYNAMIC SPEED
bool graphicScroller(bool bInit) {
  const uint8_t width = 3;
  const uint8_t offset = display.getGraphicObject()->getColumnCount()/3;
  static uint8_t idx = 0;

  if (bInit || speedChanged) {
    if (bInit) {
      resetMatrix();
      idx = 0;
    }
    bInit = false;
    speedChanged = false;
  }

  if (millis()-prevTimeAnim < getAnimationDelay(50)) return(bInit);
  prevTimeAnim = millis();

  display.getGraphicObject()->control(MD_MAX72XX::UPDATE, MD_MAX72XX::OFF);
  display.getGraphicObject()->transform(MD_MAX72XX::TSL);
  display.getGraphicObject()->setColumn(0, idx>=0 && idx<width ? 0xff : 0);
  if (++idx == offset) idx = 0;
  display.getGraphicObject()->control(MD_MAX72XX::UPDATE, MD_MAX72XX::ON);
  return(bInit);
}

// Eyes Animation - DYNAMIC SPEED
bool graphicEyes(bool bInit) {
  #define NUM_EYES 2
  const uint8_t eyeOpen[] = { 0x18, 0x3c, 0x66, 0x66 };
  const uint8_t eyeClose[] = { 0x18, 0x3c, 0x3c, 0x3c };
  const uint8_t offset = display.getGraphicObject()->getColumnCount()/(NUM_EYES+1);
  const uint8_t dataSize = sizeof(eyeOpen)/sizeof(eyeOpen[0]);
  bool bOpen;

  if (bInit || speedChanged) {
    if (bInit) {
      resetMatrix();
    }
    bInit = false;
    speedChanged = false;
  }

  if (millis()-prevTimeAnim < getAnimationDelay(200)) return(bInit);
  prevTimeAnim = millis();

  bOpen = (random(1000) > 100);

  display.getGraphicObject()->control(MD_MAX72XX::UPDATE, MD_MAX72XX::OFF);
  for (uint8_t e=1; e<=NUM_EYES; e++) {
    for (uint8_t i=0; i<dataSize; i++) {
      display.getGraphicObject()->setColumn((e*offset)-dataSize+i, bOpen ? eyeOpen[i] : eyeClose[i]);
      display.getGraphicObject()->setColumn((e*offset)+dataSize-i-1, bOpen ? eyeOpen[i] : eyeClose[i]);
    }
  }
  display.getGraphicObject()->control(MD_MAX72XX::UPDATE, MD_MAX72XX::ON);
  return(bInit);
}

// Arrow Scroll Animation - DYNAMIC SPEED
bool graphicArrowScroll(bool bInit) {
  const uint8_t arrow[] = { 0x3c, 0x66, 0xc3, 0x99 };
  const uint8_t dataSize = sizeof(arrow)/sizeof(arrow[0]);
  static uint8_t idx = 0;

  if (bInit || speedChanged) {
    if (bInit) {
      resetMatrix();
    }
    bInit = false;
    speedChanged = false;
  }

  if (millis()-prevTimeAnim < getAnimationDelay(100)) return(bInit);
  prevTimeAnim = millis();

  display.getGraphicObject()->control(MD_MAX72XX::UPDATE, MD_MAX72XX::OFF);
  display.getGraphicObject()->transform(MD_MAX72XX::TSL);
  display.getGraphicObject()->setColumn(0, arrow[idx++]);
  if (idx == dataSize) idx = 0;
  display.getGraphicObject()->control(MD_MAX72XX::UPDATE, MD_MAX72XX::ON);
  return(bInit);
}

// Invader Animation - DYNAMIC SPEED
bool graphicInvader(bool bInit) {
  const uint8_t invader1[] = { 0x0e, 0x98, 0x7d, 0x36, 0x3c };
  const uint8_t invader2[] = { 0x70, 0x18, 0x7d, 0xb6, 0x3c };
  const uint8_t dataSize = sizeof(invader1)/sizeof(invader1[0]);
  static int8_t idx;
  static bool iType;

  if (bInit || speedChanged) {
    if (bInit) {
      resetMatrix();
      idx = -dataSize;
      iType = false;
    }
    bInit = false;
    speedChanged = false;
  }

  if (millis()-prevTimeAnim < getAnimationDelay(150)) return(bInit);
  prevTimeAnim = millis();

  display.getGraphicObject()->control(MD_MAX72XX::UPDATE, MD_MAX72XX::OFF);
  display.getGraphicObject()->clear();
  for (uint8_t i=0; i<dataSize; i++) {
    display.getGraphicObject()->setColumn(idx-dataSize+i, iType ? invader1[i] : invader2[i]);
    display.getGraphicObject()->setColumn(idx+dataSize-i-1, iType ? invader1[i] : invader2[i]);
  }
  idx++;
  if (idx == display.getGraphicObject()->getColumnCount()+(dataSize*2)) bInit = true;
  iType = !iType;
  display.getGraphicObject()->control(MD_MAX72XX::UPDATE, MD_MAX72XX::ON);
  return(bInit);
}

// Pacman Animation - DYNAMIC SPEED
bool graphicPacman(bool bInit) {
  #define MAX_FRAMES 4
  #define PM_DATA_WIDTH 18
  const uint8_t pacman[MAX_FRAMES][PM_DATA_WIDTH] = {
    { 0x3c, 0x7e, 0x7e, 0xff, 0xe7, 0xc3, 0x81, 0x00, 0x00, 0x00, 0x00, 0xfe, 0x7b, 0xf3, 0x7f, 0xfb, 0x73, 0xfe },
    { 0x3c, 0x7e, 0xff, 0xff, 0xe7, 0xe7, 0x42, 0x00, 0x00, 0x00, 0x00, 0xfe, 0x7b, 0xf3, 0x7f, 0xfb, 0x73, 0xfe },
    { 0x3c, 0x7e, 0xff, 0xff, 0xff, 0xe7, 0x66, 0x24, 0x00, 0x00, 0x00, 0xfe, 0x7b, 0xf3, 0x7f, 0xfb, 0x73, 0xfe },
    { 0x3c, 0x7e, 0xff, 0xff, 0xff, 0xff, 0x7e, 0x3c, 0x00, 0x00, 0x00, 0xfe, 0x7b, 0xf3, 0x7f, 0xfb, 0x73, 0xfe },
  };

  static int16_t idx;
  static uint8_t frame;
  static uint8_t deltaFrame;

  if (bInit || speedChanged) {
    if (bInit) {
      resetMatrix();
      idx = -1;
      frame = 0;
      deltaFrame = 1;
    }
    bInit = false;
    speedChanged = false;
  }

  if (millis() - prevTimeAnim < getAnimationDelay(100)) return(bInit);
  prevTimeAnim = millis();

  display.getGraphicObject()->control(MD_MAX72XX::UPDATE, MD_MAX72XX::OFF);
  display.getGraphicObject()->clear();

  for (uint8_t i = 0; i<PM_DATA_WIDTH; i++)
    display.getGraphicObject()->setColumn(idx - PM_DATA_WIDTH + i, 0);
  idx++;
  for (uint8_t i = 0; i<PM_DATA_WIDTH; i++)
    display.getGraphicObject()->setColumn(idx - PM_DATA_WIDTH + i, pacman[frame][i]);

  frame += deltaFrame;
  if (frame == 0 || frame == MAX_FRAMES - 1)
    deltaFrame = -deltaFrame;

  if (idx == display.getGraphicObject()->getColumnCount() + PM_DATA_WIDTH) bInit = true;
  display.getGraphicObject()->control(MD_MAX72XX::UPDATE, MD_MAX72XX::ON);
  return(bInit);
}

// Arrow Rotate Animation - DYNAMIC SPEED
bool graphicArrowRotate(bool bInit) {
  static uint16_t idx;
  uint8_t arrow[8] = { 0b00000000, 0b00011000, 0b00111100, 0b01111110, 0b00011000, 0b00011000, 0b00011000, 0b00000000 };
  MD_MAX72XX::transformType_t t[] = {
    MD_MAX72XX::TRC, MD_MAX72XX::TRC,
    MD_MAX72XX::TSR, MD_MAX72XX::TSR, MD_MAX72XX::TSR, MD_MAX72XX::TSR, MD_MAX72XX::TSR, MD_MAX72XX::TSR, MD_MAX72XX::TSR, MD_MAX72XX::TSR,
    MD_MAX72XX::TRC, MD_MAX72XX::TRC,
    MD_MAX72XX::TSL, MD_MAX72XX::TSL, MD_MAX72XX::TSL, MD_MAX72XX::TSL, MD_MAX72XX::TSL, MD_MAX72XX::TSL, MD_MAX72XX::TSL, MD_MAX72XX::TSL,
    MD_MAX72XX::TRC,
  };

  if (bInit || speedChanged) {
    if (bInit) {
      resetMatrix();
      idx = 0;
      display.getGraphicObject()->control(MD_MAX72XX::UPDATE, MD_MAX72XX::OFF);
      for (uint8_t j = 0; j<display.getGraphicObject()->getDeviceCount(); j++)
        display.getGraphicObject()->setBuffer(((j + 1)*8) - 1, 8, arrow);
      display.getGraphicObject()->control(MD_MAX72XX::UPDATE, MD_MAX72XX::ON);
    }
    bInit = false;
    speedChanged = false;
  }

  if (millis() - prevTimeAnim < getAnimationDelay(200)) return(bInit);
  prevTimeAnim = millis();

  display.getGraphicObject()->control(MD_MAX72XX::WRAPAROUND, MD_MAX72XX::ON);
  display.getGraphicObject()->transform(t[idx++]);
  display.getGraphicObject()->control(MD_MAX72XX::WRAPAROUND, MD_MAX72XX::OFF);

  if (idx == (sizeof(t) / sizeof(t[0]))) bInit = true;
  return(bInit);
}

// Sinewave Animation - DYNAMIC SPEED
bool graphicSinewave(bool bInit) {
  static uint8_t curWave = 0;
  static uint8_t idx;
  #define SW_DATA_WIDTH 11
  const uint8_t waves[][SW_DATA_WIDTH] = {
    { 9, 8, 6, 1, 6, 24, 96, 128, 96, 16, 0 },
    { 6, 12, 2, 1, 2, 12, 48, 64, 48, 0, 0 },
    { 10, 12, 2, 1, 2, 12, 48, 64, 128, 64, 48 },
  };
  const uint8_t WAVE_COUNT = sizeof(waves) / (SW_DATA_WIDTH * sizeof(uint8_t));

  if (bInit || speedChanged) {
    if (bInit) {
      resetMatrix();
      idx = 1;
    }
    bInit = false;
    speedChanged = false;
  }

  if (millis() - prevTimeAnim < getAnimationDelay(50)) return(bInit);
  prevTimeAnim = millis();

  display.getGraphicObject()->control(MD_MAX72XX::WRAPAROUND, MD_MAX72XX::ON);
  display.getGraphicObject()->transform(MD_MAX72XX::TSL);
  display.getGraphicObject()->setColumn(0, waves[curWave][idx++]);
  if (idx > waves[curWave][0]) {
    curWave = random(WAVE_COUNT);
    idx = 1;
  }
  display.getGraphicObject()->control(MD_MAX72XX::WRAPAROUND, MD_MAX72XX::OFF);
  return(bInit);
}

// Snake Pattern Animation - DYNAMIC SPEED
bool graphicSnake(bool bInit) {
  static uint8_t snakeLength = 4;
  static uint8_t snakePos = 0;
  static int8_t snakeDir = 1;
  
  if (bInit || speedChanged) {
    if (bInit) {
      resetMatrix();
      snakePos = 0;
      snakeDir = 1;
    }
    bInit = false;
    speedChanged = false;
  }

  if (millis()-prevTimeAnim < getAnimationDelay(120)) return(bInit);
  
  display.getGraphicObject()->control(MD_MAX72XX::UPDATE, MD_MAX72XX::OFF);
  display.getGraphicObject()->clear();
  
  snakePos += snakeDir;
  
  if (snakePos >= display.getGraphicObject()->getColumnCount() - snakeLength || snakePos == 0) {
    snakeDir = -snakeDir;
  }
  
  for (uint8_t i=0; i<snakeLength; i++) {
    if (snakePos + i < display.getGraphicObject()->getColumnCount()) {
      for (uint8_t row=1; row<7; row++) {
        display.getGraphicObject()->setPoint(row, snakePos + i, true);
      }
    }
  }
  
  display.getGraphicObject()->control(MD_MAX72XX::UPDATE, MD_MAX72XX::ON);
  prevTimeAnim = millis();
  return(bInit);
}

// Space Invader Animation - DYNAMIC SPEED
bool graphicSpaceInvader(bool bInit) {
  const uint8_t invader1[] = { 0x0e, 0x98, 0x7d, 0x36, 0x3c };
  const uint8_t invader2[] = { 0x70, 0x18, 0x7d, 0xb6, 0x3c };
  const uint8_t dataSize = sizeof(invader1)/sizeof(invader1[0]);
  static int8_t idx;
  static bool iType;

  if (bInit || speedChanged) {
    if (bInit) {
      resetMatrix();
      idx = -dataSize;
      iType = false;
    }
    bInit = false;
    speedChanged = false;
  }

  if (millis()-prevTimeAnim < getAnimationDelay(150)) return(bInit);
  prevTimeAnim = millis();

  display.getGraphicObject()->control(MD_MAX72XX::UPDATE, MD_MAX72XX::OFF);
  display.getGraphicObject()->clear();
  for (uint8_t i=0; i<dataSize; i++) {
    display.getGraphicObject()->setColumn(idx-dataSize+i, iType ? invader1[i] : invader2[i]);
    display.getGraphicObject()->setColumn(idx+dataSize-i-1, iType ? invader1[i] : invader2[i]);
  }
  idx++;
  if (idx == display.getGraphicObject()->getColumnCount()+(dataSize*2)) bInit = true;
  iType = !iType;
  display.getGraphicObject()->control(MD_MAX72XX::UPDATE, MD_MAX72XX::ON);
  return(bInit);
}

// Scrolling Bar Animation - DYNAMIC SPEED
bool graphicScrollingBar(bool bInit) {
  const uint8_t width = 3;
  const uint8_t offset = display.getGraphicObject()->getColumnCount()/3;
  static uint8_t idx = 0;

  if (bInit || speedChanged) {
    if (bInit) {
      resetMatrix();
      idx = 0;
    }
    bInit = false;
    speedChanged = false;
  }

  if (millis()-prevTimeAnim < getAnimationDelay(50)) return(bInit);
  prevTimeAnim = millis();

  display.getGraphicObject()->control(MD_MAX72XX::UPDATE, MD_MAX72XX::OFF);
  display.getGraphicObject()->transform(MD_MAX72XX::TSL);
  display.getGraphicObject()->setColumn(0, idx>=0 && idx<width ? 0xff : 0);
  if (++idx == offset) idx = 0;
  display.getGraphicObject()->control(MD_MAX72XX::UPDATE, MD_MAX72XX::ON);
  return(bInit);
}

// ========== STYLE MODE FUNCTIONS ==========
// Full Real Daft Punk Animation Sequence - DYNAMIC SPEED
void runDaftPunkAnimations() {
  static boolean changeState = false;

  uint16_t animSpeed = getEffectiveSpeed();
  
  if (millis()-prevTimeDemo >= 1000) {
    prevTimeDemo = millis();
    if (--timeDemo == 0) {
      timeDemo = 6; // 6 seconds per animation
      changeState = true;
    }
  }

  if (changeState || speedChanged) {
    currentState++;
    restartAnim = true;
    changeState = false;
    speedChanged = false;
  }

  // Real Daft Punk animations in sequence
  switch(currentState) {
    case 0: 
      if (restartAnim) {
        display.displayText(daftMessages[0], PA_CENTER, animSpeed, 0, PA_SCROLL_LEFT, PA_SCROLL_LEFT);
        restartAnim = false;
      }
      if (display.displayAnimate()) {
        display.displayReset();
        restartAnim = true;
      }
      break;
    case 1: restartAnim = graphicMidline1(restartAnim); break;
    case 2: restartAnim = graphicMidline2(restartAnim); break;
    case 3: restartAnim = graphicScanner(restartAnim); break;
    case 4: restartAnim = graphicRandom(restartAnim); break;
    case 5: restartAnim = graphicFade(restartAnim); break;
    case 6: restartAnim = graphicSpectrum1(restartAnim); break;
    case 7: restartAnim = graphicHeartbeat(restartAnim); break;
    case 8: restartAnim = graphicHearts(restartAnim); break;
    case 9: restartAnim = graphicEyes(restartAnim); break;
    case 10: restartAnim = graphicBounceBall(restartAnim); break;
    case 11: restartAnim = graphicArrowScroll(restartAnim); break;
    case 12: restartAnim = graphicScroller(restartAnim); break;
    case 13: restartAnim = graphicWiper(restartAnim); break;
    case 14: restartAnim = graphicInvader(restartAnim); break;
    case 15: restartAnim = graphicPacman(restartAnim); break;
    case 16: restartAnim = graphicArrowRotate(restartAnim); break;
    case 17: restartAnim = graphicSpectrum2(restartAnim); break;
    case 18: restartAnim = graphicSinewave(restartAnim); break;
    case 19: 
      if (restartAnim) {
        display.displayText(daftMessages[1], PA_CENTER, animSpeed, 0, PA_SCROLL_LEFT, PA_SCROLL_LEFT);
        restartAnim = false;
      }
      if (display.displayAnimate()) {
        display.displayReset();
        restartAnim = true;
      }
      break;
    case 20: 
      if (restartAnim) {
        display.displayText(daftMessages[2], PA_CENTER, animSpeed, 0, PA_SCROLL_LEFT, PA_SCROLL_LEFT);
        restartAnim = false;
      }
      if (display.displayAnimate()) {
        display.displayReset();
        restartAnim = true;
      }
      break;
    case 21: 
      if (restartAnim) {
        display.displayText(daftMessages[3], PA_CENTER, animSpeed, 0, PA_SCROLL_LEFT, PA_SCROLL_LEFT);
        restartAnim = false;
      }
      if (display.displayAnimate()) {
        display.displayReset();
        restartAnim = true;
      }
      break;
    case 22: 
      if (restartAnim) {
        display.displayText(daftMessages[4], PA_CENTER, animSpeed, 0, PA_SCROLL_LEFT, PA_SCROLL_LEFT);
        restartAnim = false;
      }
      if (display.displayAnimate()) {
        display.displayReset();
        restartAnim = true;
      }
      break;
    case 23: 
      if (restartAnim) {
        display.displayText(daftMessages[5], PA_CENTER, animSpeed, 0, PA_SCROLL_LEFT, PA_SCROLL_LEFT);
        restartAnim = false;
      }
      if (display.displayAnimate()) {
        display.displayReset();
        restartAnim = true;
      }
      break;
    default: 
      currentState = 0;
      restartAnim = true;
      break;
  }
}

// Specific Animation Runner
void runSpecificAnimation() {
  switch(specificAnimation) {
    case 2: 
      restartAnim = graphicSpectrum1(restartAnim); 
      break;
    case 3: 
      restartAnim = graphicSpectrum2(restartAnim); 
      break;
    case 4: 
      restartAnim = graphicHearts(restartAnim);
      break;
    case 5: 
      restartAnim = graphicFade(restartAnim);
      break;
    case 6: 
      restartAnim = graphicScanner(restartAnim); 
      break;
    case 7: 
      restartAnim = graphicSnake(restartAnim); 
      break;
    case 8: 
      restartAnim = graphicMidline2(restartAnim); 
      break;
    case 9: 
      restartAnim = graphicHeartbeat(restartAnim); 
      break;
    case 10: 
      restartAnim = graphicSinewave(restartAnim); 
      break;
    case 11: 
      restartAnim = graphicWiper(restartAnim); 
      break;
    case 12: 
      restartAnim = graphicScanner(restartAnim); 
      break;
    case 13: 
      restartAnim = graphicPacman(restartAnim); 
      break;
    case 14: 
      restartAnim = graphicBounceBall(restartAnim); 
      break;
    case 15: 
      restartAnim = graphicArrowScroll(restartAnim); 
      break;
    case 16: 
      restartAnim = graphicArrowRotate(restartAnim); 
      break;
    case 17: 
      restartAnim = graphicScroller(restartAnim); 
      break;
    case 18: 
      restartAnim = graphicSpaceInvader(restartAnim); 
      break;
    case 19: 
      restartAnim = graphicRandom(restartAnim); 
      break;
    case 20: 
      restartAnim = graphicEyes(restartAnim); 
      break;
    default: 
      specificAnimationMode = false; 
      break;
  }
}

// Text Effect Runner - DYNAMIC SPEED UPDATE
void runTextEffect() {

  // Check if speed changed and we need to restart
  if (speedChanged && (millis() - lastSpeedChange > 100)) {
    display.displayReset();
    strcpy(curMessage, newMessage);
    newMessageAvailable = true;
    speedChanged = false;
    Serial.println("Speed changed - restarting text effect");
  }
  
  if (newMessageAvailable) {
    display.displayReset();
    strcpy(curMessage, newMessage);
    newMessageAvailable = false;
    
    uint16_t effectSpeed = getEffectiveSpeed();
    
    switch(currentTextStyle) {
      case 1: // Normal Text (No Scroll) - Center align
        display.displayText(curMessage, PA_CENTER, 0, 0, PA_PRINT, PA_NO_EFFECT);
        break;
      case 2: // Open Effect
        display.displayText(curMessage, PA_CENTER, effectSpeed, 0, PA_OPENING, PA_CLOSING);
        break;
      case 3: // Close Effect  
        display.displayText(curMessage, PA_CENTER, effectSpeed, 2000, PA_CLOSING, PA_OPENING);
        break;
      case 4: // SCROLL_LEFT
        display.displayText(curMessage, PA_LEFT, effectSpeed, 0, PA_SCROLL_LEFT, PA_SCROLL_LEFT);
        break;
      case 5: // SCROLL_RIGHT
        display.displayText(curMessage, PA_RIGHT, effectSpeed, 0, PA_SCROLL_RIGHT, PA_SCROLL_RIGHT);
        break;
      case 6: // SCROLL_UP
        display.displayText(curMessage, PA_CENTER, effectSpeed, 0, PA_SCROLL_UP, PA_SCROLL_UP);
        break;
      case 7: // SCROLL_DOWN
        display.displayText(curMessage, PA_CENTER, effectSpeed, 0, PA_SCROLL_DOWN, PA_SCROLL_DOWN);
        break;
      case 8: // WIPE
        display.displayText(curMessage, PA_CENTER, effectSpeed, 0, PA_WIPE, PA_WIPE);
        break;
      case 9: // WIPE_CURSOR
        display.displayText(curMessage, PA_CENTER, effectSpeed, 0, PA_WIPE_CURSOR, PA_WIPE_CURSOR);
        break;
      case 10: // OPENING
        display.displayText(curMessage, PA_CENTER, effectSpeed, 0, PA_OPENING, PA_OPENING);
        break;
      case 11: // OPENING_CURSOR
        display.displayText(curMessage, PA_CENTER, effectSpeed, 1000, PA_OPENING_CURSOR, PA_CLOSING_CURSOR);
        break;
      case 12: // SLICE
        display.displayText(curMessage, PA_CENTER, effectSpeed, 0, PA_SCAN_HORIZ, PA_SCAN_HORIZ);
        break;
      case 13: // BLINDS
        display.displayText(curMessage, PA_CENTER, effectSpeed, 0, PA_BLINDS, PA_BLINDS);
        break;
      case 14: // DISSOLVE
        display.displayText(curMessage, PA_CENTER, effectSpeed, 0, PA_DISSOLVE, PA_DISSOLVE);
        break;
      case 15: // MESH
        display.displayText(curMessage, PA_CENTER, effectSpeed, 0, PA_MESH, PA_MESH);
        break;
      case 16: // FADE
        display.displayText(curMessage, PA_CENTER, effectSpeed, 0, PA_FADE, PA_FADE);
        break;
      case 17: // SCROLL UP LEFT
        display.displayText(curMessage, PA_CENTER, effectSpeed, 0, PA_SCROLL_UP_LEFT, PA_SCROLL_UP_LEFT);
        break;
      case 18: // SCROLL UP RIGHT
        display.displayText(curMessage, PA_CENTER, effectSpeed, 0, PA_SCROLL_UP_RIGHT, PA_SCROLL_UP_RIGHT);
        break;
      case 19: // GROW UP
        display.displayText(curMessage, PA_CENTER, effectSpeed, 0, PA_GROW_UP, PA_GROW_UP);
        break;
      case 20: // GROW DOWN
        display.displayText(curMessage, PA_CENTER, effectSpeed, 2000, PA_GROW_DOWN, PA_GROW_DOWN);
        break;
      case 21: // PRINT (No animation)
        display.displayText(curMessage, PA_CENTER, 0, 0, PA_PRINT, PA_NO_EFFECT);
        break;
      case 22: // SCAN VERT
        display.displayText(curMessage, PA_CENTER, effectSpeed, 0, PA_SCAN_VERT, PA_SCAN_VERT);
        break;
      case 23: // SCROLL LEFT-RIGHT PING PONG
        display.displayText(curMessage, PA_CENTER, effectSpeed, 0, PA_SCROLL_LEFT, PA_SCROLL_RIGHT);
        break;
      case 24: // SCROLL UP-DOWN PING PONG
        display.displayText(curMessage, PA_CENTER, effectSpeed, 0, PA_SCROLL_UP, PA_SCROLL_DOWN);
        break;
      case 25: // SPRITE EFFECT
        display.displayText(curMessage, PA_CENTER, effectSpeed, 0, PA_SCROLL_LEFT, PA_SCROLL_LEFT);
        break;
      // In the runTextEffect() function, add this case:
// In the runTextEffect() function, replace the case 26 with this:
case 26: // STATIC LCD DIGITS/ALPHABET (NO ANIMATION)
    if (newMessageAvailable) {
        display.displayClear();
        display.getGraphicObject()->clear();
        drawLCDStaticText(newMessage);
        newMessageAvailable = false;
        
        Serial.print("LCD Static Text: ");
        Serial.println(newMessage);
        
        if (passwordEntered) {
            SerialBT.print("LCD Static Text: ");
            SerialBT.println(newMessage);
        }
    }
    // DO NOT clear the display - keep it static
    break;
    // Nothing else to do - text stays static
    break;
      case 27: // LCD DIGITS/ALPHABET SCROLL LEFT
        // Handle scrolling in main loop
        break;
      default:
        display.displayText(curMessage, PA_CENTER, effectSpeed, 0, PA_SCROLL_LEFT, PA_SCROLL_LEFT);
        break;
    }
    
    // Show current effect settings
    uint16_t defaultSpeed = defaultTextStyleSpeeds[currentTextStyle];
    uint16_t actualSpeed = effectSpeed;
    
    Serial.print("Text Effect ");
    Serial.print(currentTextStyle);
    Serial.print(" - Default Speed: ");
    Serial.print(defaultSpeed);
    Serial.print("ms, Current Speed: ");
    Serial.print(actualSpeed);
    Serial.print("ms, Brightness: ");
    Serial.println(currentGlobalBrightness);
    
    if (passwordEntered) {
      SerialBT.print("Text Effect ");
      SerialBT.print(currentTextStyle);
      SerialBT.print(" - Default Speed: ");
      SerialBT.print(defaultSpeed);
      SerialBT.print("ms, Current Speed: ");
      SerialBT.print(actualSpeed);
      SerialBT.print("ms, Brightness: ");
      SerialBT.println(currentGlobalBrightness);
    }
  }
  
  if (currentTextStyle == 27) {
    // LCD Scrolling text is handled separately in main loop
  } else if (currentTextStyle == 26) {
    // LCD Static text - do nothing (already drawn)
  } else if (display.displayAnimate()) {
    display.displayReset();
  }
}

// Normal Text Scrolling - DYNAMIC SPEED UPDATE
void scrollText() {
  // Check if speed changed and we need to restart
  if (speedChanged && (millis() - lastSpeedChange > 100)) {
    display.displayReset();
    newMessageAvailable = true;
    speedChanged = false;
  }
  
  if (newMessageAvailable) {
    display.displayReset();
    strcpy(curMessage, newMessage);
    newMessageAvailable = false;
    uint16_t effectSpeed = getEffectiveSpeed();
    display.displayText(curMessage, PA_LEFT, effectSpeed, 0, PA_SCROLL_LEFT, PA_SCROLL_LEFT);
    
    Serial.print("Text Scrolling - Default Speed: ");
    Serial.print(defaultStyleSpeeds[0]);
    Serial.print("ms, Current Speed: ");
    Serial.print(effectSpeed);
    Serial.print("ms, Brightness: ");
    Serial.println(currentGlobalBrightness);
    
    if (passwordEntered) {
      SerialBT.print("Text Scrolling - Default Speed: ");
      SerialBT.print(defaultStyleSpeeds[0]);
      SerialBT.print("ms, Current Speed: ");
      SerialBT.print(effectSpeed);
      SerialBT.print("ms, Brightness: ");
      SerialBT.println(currentGlobalBrightness);
    }
  }
  
  if (display.displayAnimate()) {
    display.displayReset();
  }
}

// Clock Mode Runner
void runClockMode() {
  if (millis() - lastSecond >= 100) {
    updateTimeWithPreciseBeep();
    updateDisplayedClockTime();
    lastSecond = millis();
  }
}

// ========== DISPLAY FUNCTIONS (Core) ==========
void updateDisplayedClockTime()
{
  uint8_t hour12 = now.hour() % 12;
  if (hour12 == 0)
    hour12 = 12;
  uint8_t hour24 = now.hour(); // 24-hour format
  uint8_t minute = now.minute();
  uint8_t second = now.second();

  if (initialDraw)
  {
    // 👇 সুইচের অবস্থা অনুযায়ী ফরম্যাট পরিবর্তন করুন
    if (use12HourFormat) {
      drawCustomTime(hour12, minute, second, colonState);
      displayedHour12 = hour12;
    } else {
      drawCustomTime(hour24, minute, second, colonState);
      displayedHour12 = hour24; // Actually storing 24-hour value
    }
    
    displayedMinute = minute;
    displayedSecond = second;
    initialDraw = false;
    return;
  }

  // Optimized drawing update
  drawColon(C1_POS, colonState);
  drawColon(C2_POS, colonState);

  if (second != displayedSecond)
  {
    drawDigit(second % 10, S2_POS);
    if (second / 10 != displayedSecond / 10)
    {
      drawDigit(second / 10, S1_POS);
    }
    displayedSecond = second;
  }

  if (minute != displayedMinute)
  {
    drawDigit(minute % 10, M2_POS);
    if (minute / 10 != displayedMinute / 10)
    {
      drawDigit(minute / 10, M1_POS);
    }
    displayedMinute = minute;
  }

  // 👇 ফরম্যাট অনুযায়ী ঘন্টা আপডেট করুন
  uint8_t currentHour = use12HourFormat ? hour12 : hour24;
  
  if (currentHour != displayedHour12)
  {
    drawDigit(currentHour % 10, H2_POS);
    if (currentHour / 10 != displayedHour12 / 10)
    {
      drawDigit(currentHour / 10, H1_POS);
    }
    displayedHour12 = currentHour;
  }
}
void updateDisplayedStopwatchTime(uint8_t hours, uint8_t minutes, uint8_t seconds)
{
  if (stopwatchInitialDraw)
  {
    drawCustomTime(hours, minutes, seconds, colonState);
    displayedStopwatchHours = hours;
    displayedStopwatchMinutes = minutes;
    displayedStopwatchSeconds = seconds;
    stopwatchInitialDraw = false;
    return;
  }

  drawColon(C1_POS, colonState);
  drawColon(C2_POS, colonState);

  if (seconds != displayedStopwatchSeconds)
  {
    drawDigit(seconds % 10, S2_POS);
    if (seconds / 10 != displayedStopwatchSeconds / 10)
    {
      drawDigit(seconds / 10, S1_POS);
    }
    displayedStopwatchSeconds = seconds;
  }

  if (minutes != displayedStopwatchMinutes)
  {
    drawDigit(minutes % 10, M2_POS);
    if (minutes / 10 != displayedStopwatchMinutes / 10)
    {
      drawDigit(minutes / 10, M1_POS);
    }
    displayedStopwatchMinutes = minutes;
  }

  if (hours != displayedStopwatchHours)
  {
    drawDigit(hours % 10, H2_POS);
    if (hours / 10 != displayedStopwatchHours / 10)
    {
      drawDigit(hours / 10, H1_POS);
    }
    displayedStopwatchHours = hours;
  }
}

// Update Time Over display (Mode 10 & 11) - BOTH BEEP AND DISPLAY
void updateTimeOverDisplay()
{
  // Clear display
  display.displayClear();
  display.setTextAlignment(PA_CENTER);
  // Blinking "TIME UP" when continuous beep is active
  if (colonState)
  {
    snprintf(displayBuffer, 10, "TIME UP");
  }
  else
  {
    snprintf(displayBuffer, 10, " ");
  }
  display.print(displayBuffer);
}



void updateInfoModeDisplay()
{
  if (infoModeNeedsUpdate)
  {
    infoModeNeedsUpdate = false;
    display.getGraphicObject()->clear();
    switch (infoDisplayState)
    {
    case 0: // Date (DD/MM/YY) - FIXED: Now uses proper year
      drawDate(now.day(), now.month(), now.year());
      break;
    case 1: // Time (HH:MM AM/PM)
    {
      uint8_t hour12 = now.hour() % 12;
      if (hour12 == 0)
        hour12 = 12;
      bool isPM = (now.hour() >= 12);
      drawTimeWithAMPM(hour12, now.minute(), isPM, colonState);
    }
    break;
    case 2: // Day (SUN, MON, etc.)
      drawDay(now.dayOfTheWeek());
      break;
    case 3:
        if (currentHour >= 9 && currentHour < 12) {      // 9am to 11:59am
      temperature = temperature + 2;
    }
    else if (currentHour >= 12 && currentHour < 17) { // 12pm to 4:59pm
      temperature = temperature + 3;
    }
    else if (currentHour >= 17 && currentHour < 21) { // 5pm to 8:59pm
      temperature = temperature - 2;
    }
    else if (currentHour >= 21 || currentHour < 0) {  // 9pm to 11:59pm
      temperature = temperature - 3;
    }
    else if (currentHour >= 0 && currentHour < 5) {   // 12am to 4:59am
      temperature = temperature - 5;
    }
    else if (currentHour >= 5 && currentHour < 9) {   // 5am to 8:59am
      // temperature unchanged
    } // Temperature
      drawTemperature(temperature);
      break;
    }
  }

  // Cycle every 8 seconds
  if (millis() - infoModeStartTime >= DISPLAY_CYCLE_INTERVAL)
  {
    infoModeStartTime = millis();
    infoDisplayState = (infoDisplayState + 1) % 4; // Cycle through 0-3
    infoModeNeedsUpdate = true;
  }
}


// Update text display (Used for menu/setting modes)
void updateTextDisplay()
{
  // Always clear when switching to text mode or initial draw
  if (displayNeedsUpdate || initialDraw)
  {
    display.displayClear();
    display.getGraphicObject()->clear();
  }

  switch (mode)
  {
  case 1:
    if (alarmEnabled)
    {
      snprintf(displayBuffer, 10, "Alarm-ON");
    }
    else
    {
      snprintf(displayBuffer, 10, " Alarm ");
    }
    display.setTextAlignment(PA_CENTER);
    display.print(displayBuffer);
    break;
  case 2:
    snprintf(displayBuffer, 10, "Timer");
    display.setTextAlignment(PA_CENTER);
    display.print(displayBuffer);
    break;
  case 3:
    snprintf(displayBuffer, 10, "Hour: %02d", alarmHour12);
    display.setTextAlignment(PA_CENTER);
    display.print(displayBuffer);
    break;
  case 4:
    snprintf(displayBuffer, 10, "Min: %02d", alarmMinute);
    display.setTextAlignment(PA_CENTER);
    display.print(displayBuffer);
    break;
  case 5:
    snprintf(displayBuffer, 10, "%s", alarmAM ? "AM" : "PM");
    display.setTextAlignment(PA_CENTER);
    display.print(displayBuffer);
    break;
  case 6:
    snprintf(displayBuffer, 10, "Hour: %02d", stopwatchHours);
    display.setTextAlignment(PA_CENTER);
    display.print(displayBuffer);
    break;
  case 7:
    snprintf(displayBuffer, 10, "Min: %02d", stopwatchMinutes);
    display.setTextAlignment(PA_CENTER);
    display.print(displayBuffer);
    break;
  case 8:
    if (!stopwatchRunning)
    {
      snprintf(displayBuffer, 10, "Sec: %02d", stopwatchSeconds);
      display.setTextAlignment(PA_CENTER);
      display.print(displayBuffer);
    }
    break;
  case 13:
    if (examEnabled)
    {
      snprintf(displayBuffer, 10, "Exam-ON");
    }
    else
    {
      snprintf(displayBuffer, 10, " Exam ");
    }
    display.setTextAlignment(PA_CENTER);
    display.print(displayBuffer);
    break;
  case 14:
    snprintf(displayBuffer, 10, "Srt-H: %02d", examStartHour);
    display.setTextAlignment(PA_CENTER);
    display.print(displayBuffer);
    break;
  case 15:
    snprintf(displayBuffer, 10, "Srt-M: %02d", examStartMin);
    display.setTextAlignment(PA_CENTER);
    display.print(displayBuffer);
    break;
  case 16:
    snprintf(displayBuffer, 10, "End-H: %02d", examEndHour);
    display.setTextAlignment(PA_CENTER);
    display.print(displayBuffer);
    break;
  case 17:
    snprintf(displayBuffer, 10, "End-M: %02d", examEndMin);
    display.setTextAlignment(PA_CENTER);
    display.print(displayBuffer);
    break;
  case 18: // INFO Mode label
    snprintf(displayBuffer, 10, "Info Mode");
    display.setTextAlignment(PA_CENTER);
    display.print(displayBuffer);
    break;
  default:
    // Do nothing for other modes
    break;
  }

  displayNeedsUpdate = false;
  initialDraw = false;
}

// Update Bluetooth Text Mode Display
void updateBluetoothTextDisplay()
{
  display.displayClear();
  display.getGraphicObject()->clear();

  switch (textStyle)
  {
  case 1: // Normal Text (No Scroll) - Center align
    display.displayText(curMessage, PA_CENTER, 0, 0, PA_PRINT, PA_NO_EFFECT);
    break;
  case 2: // Open Effect
    display.displayText(curMessage, PA_CENTER, effectSpeed, 0, PA_OPENING, PA_CLOSING);
    break;
  case 3: // Close Effect
    display.displayText(curMessage, PA_CENTER, effectSpeed, 2000, PA_CLOSING, PA_OPENING);
    break;
  case 4: // SCROLL_LEFT
    display.displayText(curMessage, PA_LEFT, effectSpeed, 0, PA_SCROLL_LEFT, PA_SCROLL_LEFT);
    break;
  case 5: // SCROLL_RIGHT
    display.displayText(curMessage, PA_RIGHT, effectSpeed, 0, PA_SCROLL_RIGHT, PA_SCROLL_RIGHT);
    break;
  case 6: // SCROLL_UP
    display.displayText(curMessage, PA_CENTER, effectSpeed, 0, PA_SCROLL_UP, PA_SCROLL_UP);
    break;
  case 7: // SCROLL_DOWN
    display.displayText(curMessage, PA_CENTER, effectSpeed, 0, PA_SCROLL_DOWN, PA_SCROLL_DOWN);
    break;
  case 8: // WIPE
    display.displayText(curMessage, PA_CENTER, effectSpeed, 0, PA_WIPE, PA_WIPE);
    break;
  case 9: // WIPE_CURSOR
    display.displayText(curMessage, PA_CENTER, effectSpeed, 0, PA_WIPE_CURSOR, PA_WIPE_CURSOR);
    break;
  case 10: // OPENING
    display.displayText(curMessage, PA_CENTER, effectSpeed, 0, PA_OPENING, PA_OPENING);
    break;
  case 11: // OPENING_CURSOR
    display.displayText(curMessage, PA_CENTER, effectSpeed, 1000, PA_OPENING_CURSOR, PA_CLOSING_CURSOR);
    break;
  case 12: // SLICE
    display.displayText(curMessage, PA_CENTER, effectSpeed, 0, PA_SCAN_HORIZ, PA_SCAN_HORIZ);
    break;
  case 13: // BLINDS
    display.displayText(curMessage, PA_CENTER, effectSpeed, 0, PA_BLINDS, PA_BLINDS);
    break;
  case 14: // DISSOLVE
    display.displayText(curMessage, PA_CENTER, effectSpeed, 0, PA_DISSOLVE, PA_DISSOLVE);
    break;
  case 15: // MESH
    display.displayText(curMessage, PA_CENTER, effectSpeed, 0, PA_MESH, PA_MESH);
    break;
  case 16: // FADE
    display.displayText(curMessage, PA_CENTER, effectSpeed, 0, PA_FADE, PA_FADE);
    break;
  case 17: // SCROLL UP LEFT
    display.displayText(curMessage, PA_CENTER, effectSpeed, 0, PA_SCROLL_UP_LEFT, PA_SCROLL_UP_LEFT);
    break;
  case 18: // SCROLL UP RIGHT
    display.displayText(curMessage, PA_CENTER, effectSpeed, 0, PA_SCROLL_UP_RIGHT, PA_SCROLL_UP_RIGHT);
    break;
  case 19: // GROW UP
    display.displayText(curMessage, PA_CENTER, effectSpeed, 0, PA_GROW_UP, PA_GROW_UP);
    break;
  case 20: // GROW DOWN
    display.displayText(curMessage, PA_CENTER, effectSpeed, 2000, PA_GROW_DOWN, PA_GROW_DOWN);
    break;
  case 21: // PRINT (No animation)
    display.displayText(curMessage, PA_CENTER, 0, 0, PA_PRINT, PA_NO_EFFECT);
    break;
  case 22: // SCAN VERT
    display.displayText(curMessage, PA_CENTER, effectSpeed, 0, PA_SCAN_VERT, PA_SCAN_VERT);
    break;
  case 23: // SCROLL LEFT-RIGHT PING PONG
    display.displayText(curMessage, PA_CENTER, effectSpeed, 0, PA_SCROLL_LEFT, PA_SCROLL_RIGHT);
    break;
  case 24: // SCROLL UP-DOWN PING PONG
    display.displayText(curMessage, PA_CENTER, effectSpeed, 0, PA_SCROLL_UP, PA_SCROLL_DOWN);
    break;
  case 25: // SPRITE EFFECT
    display.displayText(curMessage, PA_CENTER, effectSpeed, 0, PA_SCROLL_LEFT, PA_SCROLL_LEFT);
    break;
  case 26: // STATIC LCD DIGITS/ALPHABET (NO ANIMATION)
    drawLCDStaticText(curMessage);
    break;
  case 27: // LCD DIGITS/ALPHABET SCROLL LEFT
    // Handle scrolling in main loop
    break;
  default:
    display.displayText(curMessage, PA_CENTER, effectSpeed, 0, PA_SCROLL_LEFT, PA_SCROLL_LEFT);
    break;
  }
}

// NEW: Clear display completely for clock off mode
void clearDisplayCompletely() {
  display.displayClear();
  display.getGraphicObject()->clear();
  display.displayReset();
}

// ========== RESET TO CLOCK MODE FUNCTION ==========
void resetToClockMode()
{
  // Don't reset if clock is off
  if (clockOff) {
    return;
  }
  
  mode = 0;
  initialDraw = true;
  displayNeedsUpdate = true;
  stopwatchInitialDraw = true;
  
  // ALL style mode variables reset
  styleModeActive = false;
  textEffectMode = false;
  specificAnimationMode = false;
  daftPunkMode = false;
  clockMode = false;
  lcdStaticMode = false;
  
  // RPT mode reset
  rptModeActive = false;
  sequenceIndex = 0;
  
  // Stop any animations
  display.displayClear();
  display.displayReset();

  // Reset display settings
  display.setSpeed(0);
  display.setPause(0);
  display.setTextAlignment(PA_CENTER);

  // Clear all buffers
  display.getGraphicObject()->clear();

  // Reset bluetooth text mode variables
  strcpy(curMessage, "Welcome");
  textStyle = 1;
  effectSpeed = 50;

  // Stop any active beeping
  stopBuzzer();

  // Reset alert flags
  alertDisplayed = false;
  examAlertActive = false;

  // Reset timer and alarm ringing flags
  stopwatchRunning = false;
  stopwatchOver = false;
  alarmRinging = false;

  Serial.println("Fully reset to clock mode");
}

// ========== BUTTON ACTIONS ==========
void incrementValue()
{
  beep(BEEP_BUTTON_FREQ, 30);
  displayNeedsUpdate = true;
  switch (mode)
  {
  case 3:
    alarmHour12 = (alarmHour12 % 12) + 1;
    break;
  case 4:
    alarmMinute = (alarmMinute + 1) % 60;
    break;
  case 5:
    alarmAM = !alarmAM;
    break;
  case 6:
    stopwatchHours = (stopwatchHours + 1) % 24;
    break;
  case 7:
    stopwatchMinutes = (stopwatchMinutes + 1) % 60;
    break;
  case 8:
    if (!stopwatchRunning)
      stopwatchSeconds = (stopwatchSeconds + 1) % 60;
    break;
  case 14:
    examStartHour = (examStartHour + 1) % 24;
    break;
  case 15:
    examStartMin = (examStartMin + 1) % 60;
    break;
  case 16:
    examEndHour = (examEndHour + 1) % 24;
    break;
  case 17:
    examEndMin = (examEndMin + 1) % 60;
    break;
  }
}

void decrementValue()
{
  beep(BEEP_BUTTON_FREQ, 30);
  displayNeedsUpdate = true;
  switch (mode)
  {
  case 3:
    alarmHour12 = (alarmHour12 == 1) ? 12 : (alarmHour12 - 1);
    break;
  case 4:
    alarmMinute = (alarmMinute == 0) ? 59 : (alarmMinute - 1);
    break;
  case 5:
    alarmAM = !alarmAM;
    break;
  case 6:
    stopwatchHours = (stopwatchHours == 0) ? 23 : (stopwatchHours - 1);
    break;
  case 7:
    stopwatchMinutes = (stopwatchMinutes == 0) ? 59 : (stopwatchMinutes - 1);
    break;
  case 8:
    if (!stopwatchRunning)
      stopwatchSeconds = (stopwatchSeconds == 0) ? 59 : (stopwatchSeconds - 1);
    break;
  case 14:
    examStartHour = (examStartHour == 0) ? 23 : (examStartHour - 1);
    break;
  case 15:
    examStartMin = (examStartMin == 0) ? 59 : (examStartMin - 1);
    break;
  case 16:
    examEndHour = (examEndHour == 0) ? 23 : (examEndHour - 1);
    break;
  case 17:
    examEndMin = (examEndMin == 0) ? 59 : (examEndMin - 1);
    break;
  }
}

// Simplified button handler
void handleButton(uint8_t pin, void (*action)())
{
  static unsigned long lastPress[7] = {0};
  uint8_t idx = pin - 25; // Adjust for ESP32 pin numbers
  if (pin == MODE_SELECT_PIN)
    idx = 0;
  else if (pin == SET_CONFIRM_PIN)
    idx = 1;
  else if (pin == INCREASE_PIN)
    idx = 2;
  else if (pin == DECREASE_PIN)
    idx = 3;
  else if (pin == DISCARD_PIN)
    idx = 4;

  if (!digitalRead(pin))
  {
    if (millis() - lastPress[idx] > 200)
    {
      lastPress[idx] = millis();
      action();
    }
    while (!digitalRead(pin))
      delay(10);
  }
}

void modeSelectAction()
{
  // Don't allow mode change if clock is off
  if (clockOff) {
    beep(800, 100);
    return;
  }
  
  // Prevent mode change during exam
  if (examEnabled)
  {
    beep(800, 100);
    return;
  }

  // If currently in TIME OVER mode, stop it and go back to mode 0
  if (mode == 10 || mode == 11)
  {
    stopBuzzer();
    alarmRinging = false;
    mode = 0;
    initialDraw = true;
    displayNeedsUpdate = true;
    beep(BEEP_BUTTON_FREQ, 100);
    return;
  }

  // If in style mode, exit to normal clock
  if (styleModeActive)
  {
    resetToClockMode();
    beep(800, 100);
    return;
  }

  // MODE CYCLE: 0 → 1 → 2 → 13 → 18 → 0
  if (mode == 0)
    mode = 1;
  else if (mode == 1)
    mode = 2;
  else if (mode == 2)
    mode = 13;
  else if (mode == 13)
    mode = 18;
  else if (mode == 18)
    mode = 0;
  else
    mode = 0;

  // Initialize INFO mode if entering mode 18
  if (mode == 18)
  {
    infoModeStartTime = millis();
    infoDisplayState = 0;
    infoModeNeedsUpdate = true;
    initialDraw = true;
  }

  initialDraw = true;
  displayNeedsUpdate = true;
  beep(BEEP_BUTTON_FREQ, 100);
}

void setConfirmAction()
{
  beep(BEEP_BUTTON_FREQ, 250);
  displayNeedsUpdate = true;

  switch (mode)
  {
  case 1:
    mode = 3;
    initialDraw = true;
    break;
  case 2:
    mode = 6;
    stopwatchHours = stopwatchMinutes = stopwatchSeconds = 0;
    initialDraw = true;
    break;
  case 3:
    mode = 4;
    initialDraw = true;
    break;
  case 4:
    mode = 5;
    initialDraw = true;
    break;
  case 5:
    alarmEnabled = true;
    saveAlarmToEEPROM();
    mode = 0;
    initialDraw = true;
    break;
  case 6:
    mode = 7;
    initialDraw = true;
    break;
  case 7:
    mode = 8;
    initialDraw = true;
    break;
  case 8:
    stopwatchTotalTime = (stopwatchHours * 3600000UL) + (stopwatchMinutes * 60000UL) + (stopwatchSeconds * 1000UL);
    if (stopwatchTotalTime > 0)
    {
      stopwatchStartTime = millis();
      stopwatchRunning = true;
      stopwatchInitialDraw = true;
      mode = 9;
    }
    break;
  case 9:
    if (stopwatchRunning)
    {
      unsigned long elapsed = millis() - stopwatchStartTime;
      if (elapsed < stopwatchTotalTime)
        stopwatchTotalTime -= elapsed;
      stopwatchRunning = false;
      mode = 2;
      initialDraw = true;
    }
    break;
  case 13:
    mode = 14;
    initialDraw = true;
    break;
  case 14:
    mode = 15;
    initialDraw = true;
    break;
  case 15:
    mode = 16;
    initialDraw = true;
    break;
  case 16:
    mode = 17;
    initialDraw = true;
    break;
  case 17:
    examEnabled = true;
    examStarted = false;
    saveExamToEEPROM();
    mode = 0;
    initialDraw = true;
    break;
  case 18: // INFO Mode - Enter display cycle
    infoModeStartTime = millis();
    infoDisplayState = 0;
    infoModeNeedsUpdate = true;
    initialDraw = true;
    break;
  }
}

void discardAction() {
  beep(BEEP_BUTTON_FREQ, 100);
  delay(100);
  beep(BEEP_BUTTON_FREQ, 100);
  displayNeedsUpdate = true;

  // 🔹 প্রথমে চেক করুন RPT মোডে আছেন কিনা
  if (rptModeActive) {
    // RPT মোডের জন্য আলাদা হ্যান্ডলিং
    handleRPTDiscard();
    return;
  }

  // নিচের লজিক শুধুমাত্র RPT মোড OFF থাকলে কাজ করবে
  if (mode == 10) {
    stopBuzzer();
    alarmRinging = false;
    alarmEnabled = false; // বাটন ৫ চাপলে এলার্ম ডিজেবল হবে
    saveAlarmToEEPROM();  // Save disabled status
    mode = 0;
    initialDraw = true;
  }
  else if (mode == 11) {
    stopBuzzer();
    stopwatchOver = false;
    mode = 0;
    initialDraw = true;
  }
  else if (examEnabled) {
    stopBuzzer();
    examEnabled = false;
    examStarted = false;
    examAlertActive = false;
    saveExamToEEPROM();
    mode = 0;
    initialDraw = true;
  }
  else if (mode == 9 && stopwatchRunning) {
    stopwatchRunning = false;
    stopBuzzer();
    resetToClockMode();
  }
  else if (mode >= 3 && mode <= 8) {
    mode = 0;
    alarmEnabled = false;
    saveAlarmToEEPROM(); // Save disabled status
    initialDraw = true;
  }
  else if (mode >=14 && mode<=17) {
    mode = 0;
    examEnabled = false;
    saveExamToEEPROM();
    initialDraw = true;
  }
  else if (mode ==1 || mode==2 || mode==13 || mode==18) {
    mode = 0;
    initialDraw = true;
  }
  else if (mode == 0) {
    if (alarmEnabled) {
      alarmEnabled = false;
      saveAlarmToEEPROM(); 
    }
    stopwatchRunning = false;
    stopwatchOver = false;
    stopBuzzer();
    initialDraw = true;   
  }
}

void handleRPTDiscard() {
  Serial.println("Discarding RPT mode only");
  rptModeActive = false;
  sequenceIndex = 0;
  
  // শুধু স্টাইল মোড রিসেট করুন
  styleModeActive = false;
  textEffectMode = false;
  specificAnimationMode = false;
  daftPunkMode = false;
  clockMode = false;
  lcdStaticMode = false;
  
  // ঘড়ি মোডে ফিরে যান
  mode = 0;
  initialDraw = true;
  displayNeedsUpdate = true;
  
  // ডিসপ্লে ক্লিয়ার করুন
  display.displayClear();
  display.getGraphicObject()->clear();
  display.displayReset();
  
  Serial.println("RPT mode discarded, back to clock");
}


void handleButtons()
{
  handleButton(MODE_SELECT_PIN, modeSelectAction);
  handleButton(SET_CONFIRM_PIN, setConfirmAction);
  handleButton(DISCARD_PIN, discardAction);

  // Increase/Decrease with long press
  static unsigned long increaseStart = 0, decreaseStart = 0;
  static bool increaseLong = false, decreaseLong = false;
  static unsigned long lastAutoInc = 0, lastAutoDec = 0;

  if (!digitalRead(INCREASE_PIN))
  {
    if (increaseStart == 0)
      increaseStart = millis();
    if (!increaseLong && millis() - increaseStart > 1000)
    {
      increaseLong = true;
      beep(BEEP_BUTTON_FREQ, 100);
    }
    if (increaseLong && millis() - lastAutoInc > 200)
    {
      lastAutoInc = millis();
      incrementValue();
    }
  }
  else
  {
    if (increaseStart > 0 && !increaseLong)
      incrementValue();
    increaseStart = 0;
    increaseLong = false;
  }

  if (!digitalRead(DECREASE_PIN))
  {
    if (decreaseStart == 0)
      decreaseStart = millis();
    if (!decreaseLong && millis() - decreaseStart > 1000)
    {
      decreaseLong = true;
      beep(BEEP_BUTTON_FREQ, 100);
    }
    if (decreaseLong && millis() - lastAutoDec > 200)
    {
      lastAutoDec = millis();
      decrementValue();
    }
  }
  else
  {
    if (decreaseStart > 0 && !decreaseLong)
      decrementValue();
    decreaseStart = 0;
    decreaseLong = false;
  }
}

// ========== LOGIC FUNCTIONS ==========
void checkAlarm()
{
  if (!alarmEnabled || examEnabled || styleModeActive || clockOff)
    return; // Ignore alarm during exam, style mode, or when clock is off
  uint32_t currentDay = now.unixtime() / 86400UL;
  if (alarmSkipDay == currentDay)
    return; // Skip today
  if (alarmRinging)
    return;

  uint8_t alarmHour24 = alarmHour12;
  if (alarmAM)
  {
    if (alarmHour12 == 12)
      alarmHour24 = 0;
    else
      alarmHour24 = alarmHour12;
  }
  else
  {
    if (alarmHour12 == 12)
      alarmHour24 = 12;
    else
      alarmHour24 = alarmHour12 + 12;
  }

  if (now.hour() == alarmHour24 && now.minute() == alarmMinute && now.second() == 0)
  {
    alarmRinging = true;
    timeOverStartTime = millis();
    mode = 10;
    displayNeedsUpdate = true;
    initialDraw = true;
    longBeep(BEEP_ALARM_FREQ); // CONTINUOUS BEEP
  }
}

void updateStopwatch()
{
  if (!stopwatchRunning || clockOff)
    return;

  unsigned long elapsed = millis() - stopwatchStartTime;
  if (elapsed < stopwatchTotalTime)
  {
    unsigned long remaining = stopwatchTotalTime - elapsed;
    uint8_t hours = remaining / 3600000;
    uint8_t minutes = (remaining % 3600000) / 60000;
    uint8_t seconds = (remaining % 60000) / 1000;
    updateDisplayedStopwatchTime(hours, minutes, seconds);

    // Switch-controlled beep during stopwatch countdown
    if (isBeepSwitchOn())
    {
      static uint8_t lastStopwatchSecond = 255;
      if (seconds != lastStopwatchSecond)
      {
        lastStopwatchSecond = seconds;
        beep(BEEP_SECOND_FREQ, 60);
      }
    }
  }
  else
  {
    stopwatchRunning = false;
    stopwatchOver = true;
    timeOverStartTime = millis();
    mode = 11;
    displayNeedsUpdate = true;
    initialDraw = true;
    stopwatchInitialDraw = true;
    longBeep(BEEP_STOPWATCH_FREQ); // CONTINUOUS BEEP
  }
}

void checkExamEvents()
{
  if (!examEnabled || clockOff)
    return;

  static uint8_t lastExamSecond = 255;
  uint8_t currentSecond = now.second();

  if (currentSecond != lastExamSecond)
  {
    lastExamSecond = currentSecond;
    uint32_t startMins = (uint32_t)examStartHour * 60 + examStartMin;
    uint32_t endMins = (uint32_t)examEndHour * 60 + examEndMin;
    bool crossDay = endMins < startMins;
    if (crossDay)
      endMins += 1440;

    uint32_t currMins = (uint32_t)now.hour() * 60 + now.minute();
    uint32_t currAdjust = currMins;
    if (crossDay && currMins < (startMins % 1440))
      currAdjust += 1440;

    uint32_t remainingTotalMins = endMins - currAdjust;

    // Last 1 minute beeps (forced, ignore switch)
    if (remainingTotalMins == 1)
    { // In the last minute
      beep(BEEP_STOPWATCH_FREQ, 60);
    }

    if (currentSecond == 0)
    { // Check triggers at minute change (second==0)
      // Start trigger
      if (!examStarted && now.hour() == examStartHour && now.minute() == examStartMin)
      {
        examAlertActive = true;
        examAlertStart = millis();
        strncpy(examAlertMessage, "START", sizeof(examAlertMessage));
        beep(BEEP_STOPWATCH_FREQ, 5000);
        examStarted = true;
        saveExamToEEPROM();
      }

      // End trigger
      if (examStarted && now.hour() == examEndHour && now.minute() == examEndMin)
      {
        examAlertActive = true;
        examAlertStart = millis();
        strncpy(examAlertMessage, "TIME UP", sizeof(examAlertMessage));
        beep(BEEP_STOPWATCH_FREQ, 5000);
      }

      if (examStarted)
      {
        // Hourly alert
        uint32_t minsFromStart = currAdjust - startMins;
        if (minsFromStart % 60 == 0 && minsFromStart > 0 && currAdjust < endMins)
        {
          uint8_t remH = remainingTotalMins / 60;
          uint8_t remM = remainingTotalMins % 60;
          snprintf(examAlertMessage, sizeof(examAlertMessage), "REM %d:%02d", remH, remM);
          examAlertActive = true;
          examAlertStart = millis();
          beep(BEEP_STOPWATCH_FREQ, 5000);
        }

        // Critical alerts (30,15,5,1 min left)
        if (remainingTotalMins == 30 || remainingTotalMins == 15 || remainingTotalMins == 5 || remainingTotalMins == 1)
        {
          uint8_t remH = remainingTotalMins / 60;
          uint8_t remM = remainingTotalMins % 60;
          snprintf(examAlertMessage, sizeof(examAlertMessage), "REM %d:%02d", remH, remM);
          examAlertActive = true;
          examAlertStart = millis();
          beep(BEEP_STOPWATCH_FREQ, 5000);
        }
      }
    }
  }
}

void updateExamAlert()
{
  if (examAlertActive && (millis() - examAlertStart >= 5000))
  {
    stopBuzzer();
    examAlertActive = false;
    alertDisplayed = false;
    initialDraw = true; // Back to default display
    if (strncmp(examAlertMessage, "TIME UP", 7) == 0)
    {
      examEnabled = false;
      examStarted = false;
      saveExamToEEPROM();
    }
  }
}

// Handle Time Over timeout
void handleTimeOverTimeout()
{
  if ((mode == 10 || mode == 11) && (millis() - timeOverStartTime > 180000))
  {
    if (mode == 10)
    {
      stopBuzzer();
      alarmRinging = false; // শুধু এলার্ম রিং বন্ধ করো, কিন্তু Enabled রাখো
    }
    else if (mode == 11)
    {
      stopBuzzer();
      stopwatchOver = false;
    }
    mode = 0;
    initialDraw = true;
    displayNeedsUpdate = true;
  }
}

// ========== STYLE COMMAND HANDLING ==========
void processStyleCommand(const char* command) {
  // Beep for every Bluetooth command
  beepBTCommand();
  
  if (strcmp(command, "style(0)") == 0) {
    daftPunkMode = false;
    specificAnimationMode = false;
    textEffectMode = false;
    clockMode = false;
    styleModeActive = true;
    resetMatrix();
    uint16_t defaultSpeed = defaultStyleSpeeds[0];
    uint16_t actualSpeed = getEffectiveSpeed();
    Serial.print("Text mode activated - Default Speed: ");
    Serial.print(defaultSpeed);
    Serial.print("ms, Current Speed: ");
    Serial.println(actualSpeed);
    if (passwordEntered) {
      SerialBT.print("Text mode activated - Default Speed: ");
      SerialBT.print(defaultSpeed);
      SerialBT.print("ms, Current Speed: ");
      SerialBT.println(actualSpeed);
    }
  }
  else if (strcmp(command, "style(1)") == 0) {
    daftPunkMode = true;
    specificAnimationMode = false;
    textEffectMode = false;
    clockMode = false;
    styleModeActive = true;
    resetMatrix();
    currentState = 0;
    restartAnim = true;
    timeDemo = 6;
    uint16_t defaultSpeed = defaultStyleSpeeds[1];
    uint16_t actualSpeed = getEffectiveSpeed();
    Serial.print("🎵 REAL DAFT PUNK Animation Sequence Activated! - Default Speed: ");
    Serial.print(defaultSpeed);
    Serial.print("ms, Current Speed: ");
    Serial.println(actualSpeed);
    if (passwordEntered) {
      SerialBT.print("🎵 REAL DAFT PUNK Animation Sequence Activated! - Default Speed: ");
      SerialBT.print(defaultSpeed);
      SerialBT.print("ms, Current Speed: ");
      SerialBT.println(actualSpeed);
    }
  }
  else if (strcmp(command, "style(2)") == 0) {
    daftPunkMode = false;
    specificAnimationMode = true;
    textEffectMode = false;
    clockMode = false;
    styleModeActive = true;
    specificAnimation = 2;
    restartAnim = true;
    resetMatrix();
    uint16_t defaultSpeed = defaultStyleSpeeds[2];
    uint16_t actualSpeed = getEffectiveSpeed();
    Serial.print("🔊 Sound Spectrum 1 Activated - Default Speed: ");
    Serial.print(defaultSpeed);
    Serial.print("ms, Current Speed: ");
    Serial.println(actualSpeed);
    if (passwordEntered) {
      SerialBT.print("🔊 Sound Spectrum 1 Activated - Default Speed: ");
      SerialBT.print(defaultSpeed);
      SerialBT.print("ms, Current Speed: ");
      SerialBT.println(actualSpeed);
    }
  }
  else if (strcmp(command, "style(3)") == 0) {
    daftPunkMode = false;
    specificAnimationMode = true;
    textEffectMode = false;
    clockMode = false;
    styleModeActive = true;
    specificAnimation = 3;
    restartAnim = true;
    resetMatrix();
    uint16_t defaultSpeed = defaultStyleSpeeds[3];
    uint16_t actualSpeed = getEffectiveSpeed();
    Serial.print("🔊 Sound Spectrum 2 Activated - Default Speed: ");
    Serial.print(defaultSpeed);
    Serial.print("ms, Current Speed: ");
    Serial.println(actualSpeed);
    if (passwordEntered) {
      SerialBT.print("🔊 Sound Spectrum 2 Activated - Default Speed: ");
      SerialBT.print(defaultSpeed);
      SerialBT.print("ms, Current Speed: ");
      SerialBT.println(actualSpeed);
    }
  }
  else if (strcmp(command, "style(4)") == 0) {
    daftPunkMode = false;
    specificAnimationMode = true;
    textEffectMode = false;
    clockMode = false;
    styleModeActive = true;
    specificAnimation = 4;
    restartAnim = true;
    resetMatrix();
    uint16_t defaultSpeed = defaultStyleSpeeds[4];
    uint16_t actualSpeed = getEffectiveSpeed();
    Serial.print("❤️ Hearts Activated - Default Speed: ");
    Serial.print(defaultSpeed);
    Serial.print("ms, Current Speed: ");
    Serial.println(actualSpeed);
    if (passwordEntered) {
      SerialBT.print("❤️ Hearts Activated - Default Speed: ");
      SerialBT.print(defaultSpeed);
      SerialBT.print("ms, Current Speed: ");
      SerialBT.println(actualSpeed);
    }
  }
  else if (strcmp(command, "style(5)") == 0) {
    daftPunkMode = false;
    specificAnimationMode = true;
    textEffectMode = false;
    clockMode = false;
    styleModeActive = true;
    specificAnimation = 5;
    restartAnim = true;
    resetMatrix();
    uint16_t defaultSpeed = defaultStyleSpeeds[5];
    uint16_t actualSpeed = getEffectiveSpeed();
    Serial.print("🌅 Fade In-Out Effect Activated - Default Speed: ");
    Serial.print(defaultSpeed);
    Serial.print("ms, Current Speed: ");
    Serial.println(actualSpeed);
    if (passwordEntered) {
      SerialBT.print("🌅 Fade In-Out Effect Activated - Default Speed: ");
      SerialBT.print(defaultSpeed);
      SerialBT.print("ms, Current Speed: ");
      SerialBT.println(actualSpeed);
    }
  }
  else if (strcmp(command, "style(6)") == 0) {
    daftPunkMode = false;
    specificAnimationMode = true;
    textEffectMode = false;
    clockMode = false;
    styleModeActive = true;
    specificAnimation = 6;
    restartAnim = true;
    resetMatrix();
    uint16_t defaultSpeed = defaultStyleSpeeds[6];
    uint16_t actualSpeed = getEffectiveSpeed();
    Serial.print("📈 Scanner Activated - Default Speed: ");
    Serial.print(defaultSpeed);
    Serial.print("ms, Current Speed: ");
    Serial.println(actualSpeed);
    if (passwordEntered) {
      SerialBT.print("📈 Scanner Activated - Default Speed: ");
      SerialBT.print(defaultSpeed);
      SerialBT.print("ms, Current Speed: ");
      SerialBT.println(actualSpeed);
    }
  }
  else if (strcmp(command, "style(7)") == 0) {
    daftPunkMode = false;
    specificAnimationMode = true;
    textEffectMode = false;
    clockMode = false;
    styleModeActive = true;
    specificAnimation = 7;
    restartAnim = true;
    resetMatrix();
    uint16_t defaultSpeed = defaultStyleSpeeds[7];
    uint16_t actualSpeed = getEffectiveSpeed();
    Serial.print("🐍 Snake Pattern Activated - Default Speed: ");
    Serial.print(defaultSpeed);
    Serial.print("ms, Current Speed: ");
    Serial.println(actualSpeed);
    if (passwordEntered) {
      SerialBT.print("🐍 Snake Pattern Activated - Default Speed: ");
      SerialBT.print(defaultSpeed);
      SerialBT.print("ms, Current Speed: ");
      SerialBT.println(actualSpeed);
    }
  }
 // processStyleCommand() ফাংশনে এই কেসটি যোগ করুন (style(7) এর পর):
else if (strcmp(command, "style(8)") == 0) {
  daftPunkMode = false;
  specificAnimationMode = true;
  textEffectMode = false;
  clockMode = false;
  styleModeActive = true;
  specificAnimation = 8;
  restartAnim = true;
  resetMatrix();
  uint16_t defaultSpeed = defaultStyleSpeeds[8];
  uint16_t actualSpeed = getEffectiveSpeed();
  Serial.print("📊 Midline 2 Activated - Default Speed: ");
  Serial.print(defaultSpeed);
  Serial.print("ms, Current Speed: ");
  Serial.println(actualSpeed);
  if (passwordEntered) {
    SerialBT.print("📊 Midline 2 Activated - Default Speed: ");
    SerialBT.print(defaultSpeed);
    SerialBT.print("ms, Current Speed: ");
    SerialBT.println(actualSpeed);
  }
}
  else if (strcmp(command, "style(9)") == 0) {
    daftPunkMode = false;
    specificAnimationMode = true;
    textEffectMode = false;
    clockMode = false;
    styleModeActive = true;
    specificAnimation = 9;
    restartAnim = true;
    resetMatrix();
    uint16_t defaultSpeed = defaultStyleSpeeds[9];
    uint16_t actualSpeed = getEffectiveSpeed();
    Serial.print("💓 Heartbeat Effect Activated - Default Speed: ");
    Serial.print(defaultSpeed);
    Serial.print("ms, Current Speed: ");
    Serial.println(actualSpeed);
    if (passwordEntered) {
      SerialBT.print("💓 Heartbeat Effect Activated - Default Speed: ");
      SerialBT.print(defaultSpeed);
      SerialBT.print("ms, Current Speed: ");
      SerialBT.println(actualSpeed);
    }
  }
  else if (strcmp(command, "style(10)") == 0) {
    daftPunkMode = false;
    specificAnimationMode = true;
    textEffectMode = false;
    clockMode = false;
    styleModeActive = true;
    specificAnimation = 10;
    restartAnim = true;
    resetMatrix();
    uint16_t defaultSpeed = defaultStyleSpeeds[10];
    uint16_t actualSpeed = getEffectiveSpeed();
    Serial.print("🌊 Sinewave Activated - Default Speed: ");
    Serial.print(defaultSpeed);
    Serial.print("ms, Current Speed: ");
    Serial.println(actualSpeed);
    if (passwordEntered) {
      SerialBT.print("🌊 Sinewave Activated - Default Speed: ");
      SerialBT.print(defaultSpeed);
      SerialBT.print("ms, Current Speed: ");
      SerialBT.println(actualSpeed);
    }
  }
  else if (strcmp(command, "style(11)") == 0) {
    daftPunkMode = false;
    specificAnimationMode = true;
    textEffectMode = false;
    clockMode = false;
    styleModeActive = true;
    specificAnimation = 11;
    restartAnim = true;
    resetMatrix();
    uint16_t defaultSpeed = defaultStyleSpeeds[11];
    uint16_t actualSpeed = getEffectiveSpeed();
    Serial.print("🧹 Wiper Effect Activated - Default Speed: ");
    Serial.print(defaultSpeed);
    Serial.print("ms, Current Speed: ");
    Serial.println(actualSpeed);
    if (passwordEntered) {
      SerialBT.print("🧹 Wiper Effect Activated - Default Speed: ");
      SerialBT.print(defaultSpeed);
      SerialBT.print("ms, Current Speed: ");
      SerialBT.println(actualSpeed);
    }
  }
  else if (strcmp(command, "style(12)") == 0) {
    daftPunkMode = false;
    specificAnimationMode = true;
    textEffectMode = false;
    clockMode = false;
    styleModeActive = true;
    specificAnimation = 12;
    restartAnim = true;
    resetMatrix();
    uint16_t defaultSpeed = defaultStyleSpeeds[12];
    uint16_t actualSpeed = getEffectiveSpeed();
    Serial.print("🔍 Scanning Bar Activated - Default Speed: ");
    Serial.print(defaultSpeed);
    Serial.print("ms, Current Speed: ");
    Serial.println(actualSpeed);
    if (passwordEntered) {
      SerialBT.print("🔍 Scanning Bar Activated - Default Speed: ");
      SerialBT.print(defaultSpeed);
      SerialBT.print("ms, Current Speed: ");
      SerialBT.println(actualSpeed);
    }
  }
  else if (strcmp(command, "style(13)") == 0) {
    daftPunkMode = false;
    specificAnimationMode = true;
    textEffectMode = false;
    clockMode = false;
    styleModeActive = true;
    specificAnimation = 13;
    restartAnim = true;
    resetMatrix();
    uint16_t defaultSpeed = defaultStyleSpeeds[13];
    uint16_t actualSpeed = getEffectiveSpeed();
    Serial.print("👻 Pacman Game Activated - Default Speed: ");
    Serial.print(defaultSpeed);
    Serial.print("ms, Current Speed: ");
    Serial.println(actualSpeed);
    if (passwordEntered) {
      SerialBT.print("👻 Pacman Game Activated - Default Speed: ");
      SerialBT.print(defaultSpeed);
      SerialBT.print("ms, Current Speed: ");
      SerialBT.println(actualSpeed);
    }
  }
  else if (strcmp(command, "style(14)") == 0) {
    daftPunkMode = false;
    specificAnimationMode = true;
    textEffectMode = false;
    clockMode = false;
    styleModeActive = true;
    specificAnimation = 14;
    restartAnim = true;
    resetMatrix();
    uint16_t defaultSpeed = defaultStyleSpeeds[14];
    uint16_t actualSpeed = getEffectiveSpeed();
    Serial.print("🏀 Bounce Ball Activated - Default Speed: ");
    Serial.print(defaultSpeed);
    Serial.print("ms, Current Speed: ");
    Serial.println(actualSpeed);
    if (passwordEntered) {
      SerialBT.print("🏀 Bounce Ball Activated - Default Speed: ");
      SerialBT.print(defaultSpeed);
      SerialBT.print("ms, Current Speed: ");
      SerialBT.println(actualSpeed);
    }
  }
  else if (strcmp(command, "style(15)") == 0) {
    daftPunkMode = false;
    specificAnimationMode = true;
    textEffectMode = false;
    clockMode = false;
    styleModeActive = true;
    specificAnimation = 15;
    restartAnim = true;
    resetMatrix();
    uint16_t defaultSpeed = defaultStyleSpeeds[15];
    uint16_t actualSpeed = getEffectiveSpeed();
    Serial.print("➡️ Arrow Scroll Activated - Default Speed: ");
    Serial.print(defaultSpeed);
    Serial.print("ms, Current Speed: ");
    Serial.println(actualSpeed);
    if (passwordEntered) {
      SerialBT.print("➡️ Arrow Scroll Activated - Default Speed: ");
      SerialBT.print(defaultSpeed);
      SerialBT.print("ms, Current Speed: ");
      SerialBT.println(actualSpeed);
    }
  }
  else if (strcmp(command, "style(16)") == 0) {
    daftPunkMode = false;
    specificAnimationMode = true;
    textEffectMode = false;
    clockMode = false;
    styleModeActive = true;
    specificAnimation = 16;
    restartAnim = true;
    resetMatrix();
    uint16_t defaultSpeed = defaultStyleSpeeds[16];
    uint16_t actualSpeed = getEffectiveSpeed();
    Serial.print("🔄 Arrow Rotate Activated - Default Speed: ");
    Serial.print(defaultSpeed);
    Serial.print("ms, Current Speed: ");
    Serial.println(actualSpeed);
    if (passwordEntered) {
      SerialBT.print("🔄 Arrow Rotate Activated - Default Speed: ");
      SerialBT.print(defaultSpeed);
      SerialBT.print("ms, Current Speed: ");
      SerialBT.println(actualSpeed);
    }
  }
  else if (strcmp(command, "style(17)") == 0) {
    daftPunkMode = false;
    specificAnimationMode = true;
    textEffectMode = false;
    clockMode = false;
    styleModeActive = true;
    specificAnimation = 17;
    restartAnim = true;
    resetMatrix();
    uint16_t defaultSpeed = defaultStyleSpeeds[17];
    uint16_t actualSpeed = getEffectiveSpeed();
    Serial.print("📏 Scroller Bar Activated - Default Speed: ");
    Serial.print(defaultSpeed);
    Serial.print("ms, Current Speed: ");
    Serial.println(actualSpeed);
    if (passwordEntered) {
      SerialBT.print("📏 Scroller Bar Activated - Default Speed: ");
      SerialBT.print(defaultSpeed);
      SerialBT.print("ms, Current Speed: ");
      SerialBT.println(actualSpeed);
    }
  }
  else if (strcmp(command, "style(18)") == 0) {
    daftPunkMode = false;
    specificAnimationMode = true;
    textEffectMode = false;
    clockMode = false;
    styleModeActive = true;
    specificAnimation = 18;
    restartAnim = true;
    resetMatrix();
    uint16_t defaultSpeed = defaultStyleSpeeds[18];
    uint16_t actualSpeed = getEffectiveSpeed();
    Serial.print("👾 Space Invader Activated - Default Speed: ");
    Serial.print(defaultSpeed);
    Serial.print("ms, Current Speed: ");
    Serial.println(actualSpeed);
    if (passwordEntered) {
      SerialBT.print("👾 Space Invader Activated - Default Speed: ");
      SerialBT.print(defaultSpeed);
      SerialBT.print("ms, Current Speed: ");
      SerialBT.println(actualSpeed);
    }
  }
  else if (strcmp(command, "style(19)") == 0) {
    daftPunkMode = false;
    specificAnimationMode = true;
    textEffectMode = false;
    clockMode = false;
    styleModeActive = true;
    specificAnimation = 19;
    restartAnim = true;
    resetMatrix();
    uint16_t defaultSpeed = defaultStyleSpeeds[19];
    uint16_t actualSpeed = getEffectiveSpeed();
    Serial.print("🎲 Random Pattern Activated - Default Speed: ");
    Serial.print(defaultSpeed);
    Serial.print("ms, Current Speed: ");
    Serial.println(actualSpeed);
    if (passwordEntered) {
      SerialBT.print("🎲 Random Pattern Activated - Default Speed: ");
      SerialBT.print(defaultSpeed);
      SerialBT.print("ms, Current Speed: ");
      SerialBT.println(actualSpeed);
    }
  }
  else if (strcmp(command, "style(20)") == 0) {
    daftPunkMode = false;
    specificAnimationMode = true;
    textEffectMode = false;
    clockMode = false;
    styleModeActive = true;
    specificAnimation = 20;
    restartAnim = true;
    resetMatrix();
    uint16_t defaultSpeed = defaultStyleSpeeds[20];
    uint16_t actualSpeed = getEffectiveSpeed();
    Serial.print("👀 Eyes Animation Activated - Default Speed: ");
    Serial.print(defaultSpeed);
    Serial.print("ms, Current Speed: ");
    Serial.println(actualSpeed);
    if (passwordEntered) {
      SerialBT.print("👀 Eyes Animation Activated - Default Speed: ");
      SerialBT.print(defaultSpeed);
      SerialBT.print("ms, Current Speed: ");
      SerialBT.println(actualSpeed);
    }
  }
 // In handleBluetooth() function, replace the textstyle handling section:
// In handleBluetooth(), update the textstyle section:
else if (strncmp(command, "textstyle(", 10) == 0) {
    // Debug: Show what we received
    Serial.print("Received command: [");
    Serial.print(command);
    Serial.println("]");
    
    int style = atoi(command + 10);
    if (style >= 1 && style <= 27) {
        daftPunkMode = false;
        specificAnimationMode = false;
        textEffectMode = true;
        clockMode = false;
        styleModeActive = true;
        currentTextStyle = style;
        
        // Set static mode flag
        lcdStaticMode = (currentTextStyle == 26);
        
        // Extract text
        char* textStart = strchr(command, ')');
        if (textStart != NULL) {
            // Move past the ')' character
            textStart++;
            
            // Copy text to newMessage
            strncpy(newMessage, textStart, sizeof(newMessage) - 1);
            newMessage[sizeof(newMessage) - 1] = '\0';
            
            // Remove any trailing whitespace first
            int len = strlen(newMessage);
            while (len > 0 && 
                  (newMessage[len-1] == ' ' || 
                   newMessage[len-1] == '\n' || 
                   newMessage[len-1] == '\r')) {
                newMessage[len-1] = '\0';
                len--;
            }
            
            // শুধুমাত্র textstyle(27) এর জন্য + যোগ করুন
            if (style == 27) {
                // Now add '+' at the end if not already present
                if (len > 0 && newMessage[len-1] != '+') {
                    if (len < sizeof(newMessage) - 1) {
                        newMessage[len] = '+';
                        newMessage[len + 1] = '\0';
                    }
                }
                
                // Debug message for textstyle(27)
                Serial.print("textstyle(27): Added + for scrolling. Text: [");
                Serial.print(newMessage);
                Serial.println("]");
                
                if (passwordEntered) {
                    SerialBT.print("textstyle(27): Added + for scrolling. Text: ");
                    SerialBT.println(newMessage);
                }
            } else {
                // textstyle(1-26) এর জন্য কোন + যোগ করবেন না
                Serial.print("textstyle(");
                Serial.print(style);
                Serial.print("): No + added. Text: [");
                Serial.print(newMessage);
                Serial.println("]");
                
                if (passwordEntered) {
                    SerialBT.print("textstyle(");
                    SerialBT.print(style);
                    SerialBT.print("): Text: ");
                    SerialBT.println(newMessage);
                }
            }
            
            newMessageAvailable = true;
        } else {
            // If no text after ), use default
            if (style == 27) {
                strcpy(newMessage, "NO TEXT+");
            } else {
                strcpy(newMessage, "NO TEXT");
            }
            newMessageAvailable = true;
        }
        
        // Clear and reset
        display.displayClear();
        display.getGraphicObject()->clear();
        display.displayReset();
        
        Serial.print("Textstyle ");
        Serial.print(style);
        Serial.print(" activated. Text: ");
        Serial.println(newMessage);
    }
}
  else if (strcmp(command, "time(1)") == 0) {
    // ক্লক মোড - রিয়েল টাইম
    daftPunkMode = false;
    specificAnimationMode = false;
    textEffectMode = false;
    clockMode = true;
    styleModeActive = true;
    resetMatrix();
    
    DateTime now = rtc.now();
    Serial.print("🕒 Real Time Clock Activated - Current Time: ");
    Serial.print(now.hour());
    Serial.print(":");
    Serial.print(now.minute());
    Serial.print(":");
    Serial.println(now.second());
    
    if (passwordEntered) {
      SerialBT.print("🕒 Real Time Clock Activated - Current Time: ");
      SerialBT.print(now.hour());
      SerialBT.print(":");
      SerialBT.print(now.minute());
      SerialBT.print(":");      
      SerialBT.println(now.second());
    }
  }
}

// ========== BLUETOOTH HANDLING ==========
// ========== BLUETOOTH HANDLING ==========
void handleBluetooth()
{
  static bool wasConnected = false; // Track previous connection state
  
  // Check connection status
  bool isConnected = SerialBT.hasClient();
  
  // Connection just established
  if (isConnected && !wasConnected) {
    Serial.println("Bluetooth connected");
    btConnected = true;
    
    // Always ask for password on every connection
    askForPassword();
    initialConnectionDone = false; // Always require auth
    passwordEntered = false; // Reset password status
  }
  
  // Connection lost
  if (!isConnected && wasConnected) {
    Serial.println("Bluetooth disconnected");
    btConnected = false;
    // Reset all password states on disconnection
    passwordEntered = false;
    passwordAsked = false;
    initialConnectionDone = false;
    passwordChangeState = PASSWORD_CHANGE_NONE; // Reset password change state
  }
  
  wasConnected = isConnected;
  
  if (SerialBT.available())
  {
    String input = SerialBT.readStringUntil('\n');
    input.trim();

    // Beep for EVERY Bluetooth command received
    beepBTCommand();
    
    // 🔹 এই লাইনটি যোগ করুন
    const char* command = input.c_str();  // String থেকে const char* convert

    // Check if this command should cancel clock off status
    // All commands except "clock off" and "clock off(...)" will cancel clock off
    if (clockOff) {
      // If not a clock off command, turn clock back on
      if (!(input == "clock off" || input.startsWith("clock off("))) {
        clockOff = false;
        clockOffUntil = 0;
        saveClockOffStatus();
        Serial.println("Clock turned ON (due to other command)");
        if (passwordEntered) {
          SerialBT.println("Clock turned ON (due to other command)");
        }
      }
    }
    
    // First check if we're in password change process
    if (passwordChangeState != PASSWORD_CHANGE_NONE) {
      processPasswordChange(input);
      return;
    }
    
    // Check if password is required (ALWAYS for every connection)
    if (!passwordEntered) {
      // First, check if this is the password itself
      processPassword(input);
      if (passwordEntered) {
        initialConnectionDone = true; // Mark authentication as done
      }
      return;
    }
    
    // Check for password change command
    if (input == "passwordchange") {
      startPasswordChangeProcess();
      return;
    }

    // Check for style commands first
    if (strncmp(command, "style(", 6) == 0 || strncmp(command, "textstyle(", 10) == 0 || strncmp(command, "time(", 5) == 0) {
      processStyleCommand(command);
      
      // 🔹 যদি textstyle command হয়, তাহলে lastSavedText-এ save করুন
      if (strncmp(command, "textstyle(", 10) == 0) {
        // Extract text from command
        char* textStart = strchr(command, ')');
        if (textStart != NULL) {
          textStart++; // Move past ')'
          strncpy(lastSavedText, textStart, sizeof(lastSavedText) - 1);
          lastSavedText[sizeof(lastSavedText) - 1] = '\0';
          
          // Clean text
          int len = strlen(lastSavedText);
          while (len > 0 && 
                (lastSavedText[len-1] == ' ' || 
                 lastSavedText[len-1] == '\n' || 
                 lastSavedText[len-1] == '\r')) {
            lastSavedText[len-1] = '\0';
            len--;
          }
          
          // Save to EEPROM
          saveLastTextToEEPROM();
          textSavedFlag = true;
          
          Serial.print("Text saved for RPT mode: ");
          Serial.println(lastSavedText);
          
          if (passwordEntered) {
            SerialBT.print("Text saved for RPT mode: ");
            SerialBT.println(lastSavedText);
          }
        }
      }
      
      return;
    }

    else if (input == "clock 24" || input == "clock24") {
  // Force 24-hour format
  use12HourFormat = false;
  saveHourFormatToEEPROM();
  initialDraw = true;
  displayNeedsUpdate = true;
  
  // বর্তমান সময় দেখান
  now = rtc.now();
  
  SerialBT.println("🕒 CLOCK SET TO 24-HOUR FORMAT");
  SerialBT.print("Current Time: ");
  SerialBT.print(now.hour());
  SerialBT.print(":");
  if (now.minute() < 10) SerialBT.print("0");
  SerialBT.print(now.minute());
  SerialBT.print(":");
  if (now.second() < 10) SerialBT.print("0");
  SerialBT.println(now.second());
  SerialBT.println("Clock will now show time in 24-hour format");
  
  // Beep confirmation
  beepBTCommand();
  delay(100);
  beepBTCommand();
}

    // Handle clock off commands
    else if (input == "clock off") {
      // Turn clock off indefinitely
      clockOff = true;
      clockOffUntil = 0;
      saveClockOffStatus();
      clearDisplayCompletely();
      
      Serial.println("Clock turned OFF - Display blank");
      SerialBT.println("Clock turned OFF - Display blank");
    }
    else if (input.startsWith("clock off(")) {
      // Parse duration from clock off(03:45)
      int startIdx = input.indexOf('(') + 1;
      int endIdx = input.indexOf(')', startIdx);
      if (endIdx != -1) {
        String durationStr = input.substring(startIdx, endIdx);
        int colonIdx = durationStr.indexOf(':');
        if (colonIdx != -1) {
          String hoursStr = durationStr.substring(0, colonIdx);
          String minsStr = durationStr.substring(colonIdx + 1);
          uint8_t hours = hoursStr.toInt();
          uint8_t mins = minsStr.toInt();
          
          if (hours <= 23 && mins <= 59) {
            // Calculate timestamp when clock should turn back on
            unsigned long currentTime = now.unixtime();
            unsigned long durationSeconds = (hours * 3600UL) + (mins * 60UL);
            clockOffUntil = currentTime + durationSeconds;
            clockOff = true;
            saveClockOffStatus();
            clearDisplayCompletely();
            
            Serial.print("Clock turned OFF for ");
            Serial.print(hours);
            Serial.print(" hours ");
            Serial.print(mins);
            Serial.println(" minutes");
            
            SerialBT.print("Clock turned OFF for ");
            SerialBT.print(hours);
            SerialBT.print(" hours ");
            SerialBT.print(mins);
            SerialBT.println(" minutes");
            
            // Calculate and show when clock will turn back on
            DateTime turnOnTime = DateTime(clockOffUntil);
            Serial.print("Clock will turn back on at: ");
            Serial.print(turnOnTime.hour());
            Serial.print(":");
            if (turnOnTime.minute() < 10) Serial.print("0");
            Serial.println(turnOnTime.minute());
            
            SerialBT.print("Clock will turn back on at: ");
            SerialBT.print(turnOnTime.hour());
            SerialBT.print(":");
            if (turnOnTime.minute() < 10) SerialBT.print("0");
            SerialBT.println(turnOnTime.minute());
          }
        }
      }
    }
    else if (input == "clock on") {
      // Turn clock back on
      clockOff = false;
      clockOffUntil = 0;
        use12HourFormat = true;
  saveHourFormatToEEPROM();
      saveClockOffStatus();
      resetToClockMode();
      
      Serial.println("Clock turned ON");
      SerialBT.println("Clock turned ON");
    }
    else if (input.startsWith("bright(")) {
      int startIdx = input.indexOf('(') + 1;
      int endIdx = input.indexOf(')', startIdx);
      if (endIdx != -1) {
        String brightStr = input.substring(startIdx, endIdx);
        uint8_t bright = brightStr.toInt();
        if (bright >= 0 && bright <= 15) {
          currentGlobalBrightness = bright;
          display.setIntensity(currentGlobalBrightness);
          saveGlobalSettingsToEEPROM();
          if (styleModeActive) {
            initialDraw = true;
          }
          SerialBT.print("Brightness set to: ");
          SerialBT.println(bright);
        }
      }
    }
else if (input.startsWith("speed(")) {
    int startIdx = input.indexOf('(') + 1;
    int endIdx = input.indexOf(')', startIdx);
    if (endIdx != -1) {
        String speedStr = input.substring(startIdx, endIdx);
        uint16_t spd = speedStr.toInt();
        if (spd >= 10 && spd <= 5000) {
            currentGlobalSpeed = spd;
            speedChanged = true;
            lastSpeedChange = millis();
            saveGlobalSettingsToEEPROM();
            
            // Show descriptive feedback
            Serial.print("⚡ Speed set to: ");
            Serial.print(spd);
            Serial.print("ms (");
            
            if (spd <= 50) {
                Serial.print("খুব দ্রুত)");
            } else if (spd <= 200) {
                Serial.print("দ্রুত)");
            } else if (spd <= 500) {
                Serial.print("মধ্যম গতি)");
            } else if (spd <= 1000) {
                Serial.print("ধীর)");
            } else {
                Serial.print("অত্যন্ত ধীর)");
            }
            
            Serial.print(" - Current mode: ");
            if (textEffectMode) {
                Serial.print("textstyle(");
                Serial.print(currentTextStyle);
                Serial.print(")");
            } else if (specificAnimationMode) {
                Serial.print("style(");
                Serial.print(specificAnimation);
                Serial.print(")");
            }
            Serial.println();
            
            if (passwordEntered) {
                SerialBT.print("⚡ Speed set to: ");
                SerialBT.print(spd);
                SerialBT.print("ms (");
                
                if (spd <= 50) {
                    SerialBT.print("Very Fast");
                } else if (spd <= 200) {
                    SerialBT.print("Fast");
                } else if (spd <= 500) {
                    SerialBT.print("Medium");
                } else if (spd <= 1000) {
                    SerialBT.print("Slow");
                } else {
                    SerialBT.print("Very Slow");
                }
                SerialBT.println(")");
            }
        }
    }
}
    else if (input == "timer off") {
      resetToClockMode();
      SerialBT.println("Timer turned off");
    }
    else if (input == "exam off") {
      examEnabled = false;
      examStarted = false;
      EEPROM.write(EEPROM_EXAM_ENABLED, 0);
      EEPROM.write(EEPROM_EXAM_STARTED, 0);
      EEPROM.write(EEPROM_EXAM_MAGIC, 0);
      EEPROM.commit();
      resetToClockMode();
      SerialBT.println("Exam mode turned off");
    }
    else if (input.startsWith("alarm(")) {
      int startIdx = input.indexOf('(') + 1;
      int endIdx = input.indexOf(')', startIdx);
      if (endIdx != -1) {
        String alarmStr = input.substring(startIdx, endIdx);
        int colonIdx = alarmStr.indexOf(':');
        int spaceIdx = alarmStr.indexOf(' ', colonIdx + 3);
        if (colonIdx != -1 && spaceIdx != -1) {
          String hhStr = alarmStr.substring(0, colonIdx);
          String mmStr = alarmStr.substring(colonIdx + 1, spaceIdx);
          String ampmStr = alarmStr.substring(spaceIdx + 1);
          alarmHour12 = hhStr.toInt();
          alarmMinute = mmStr.toInt();
          alarmAM = (ampmStr == "AM");
          if (alarmHour12 >= 1 && alarmHour12 <= 12 && alarmMinute >= 0 && alarmMinute <= 59) {
            alarmEnabled = true;
            saveAlarmToEEPROM();
            resetToClockMode();
            SerialBT.println("Alarm set successfully");
          }
        }
      }
    }
    else if (input == "alarm(off)" || input == "todayalarmoff") {
      alarmSkipDay = now.unixtime() / 86400UL;
      saveAlarmToEEPROM();
      if (alarmRinging) {
        stopBuzzer();
        alarmRinging = false;
      }
      resetToClockMode();
      SerialBT.println("Today's alarm skipped");
    }
    else if (input == "alarmoff") {
      alarmEnabled = false;
      saveAlarmToEEPROM();
      if (alarmRinging) {
        stopBuzzer();
        alarmRinging = false;
      }
      resetToClockMode();
      SerialBT.println("Alarm turned off");
    }
    else if (input.startsWith("timer(")) {
      int startIdx = input.indexOf('(') + 1;
      int endIdx = input.indexOf(')', startIdx);
      if (endIdx != -1) {
        String timerStr = input.substring(startIdx, endIdx);
        int firstColon = timerStr.indexOf(':');
        int secondColon = timerStr.indexOf(':', firstColon + 1);
        String hhStr, mmStr, ssStr = "0";
        if (firstColon != -1) {
          hhStr = timerStr.substring(0, firstColon);
          if (secondColon != -1) {
            mmStr = timerStr.substring(firstColon + 1, secondColon);
            ssStr = timerStr.substring(secondColon + 1);
          } else {
            mmStr = timerStr.substring(firstColon + 1);
          }
          stopwatchHours = hhStr.toInt();
          stopwatchMinutes = mmStr.toInt();
          stopwatchSeconds = ssStr.toInt();
          if (stopwatchHours >= 0 && stopwatchHours <= 23 && stopwatchMinutes >= 0 && stopwatchMinutes <= 59 && stopwatchSeconds >= 0 && stopwatchSeconds <= 59) {
            stopwatchTotalTime = (stopwatchHours * 3600000UL) + (stopwatchMinutes * 60000UL) + (stopwatchSeconds * 1000UL);
            if (stopwatchTotalTime > 0) {
              stopwatchStartTime = millis();
              stopwatchRunning = true;
              stopwatchInitialDraw = true;
              mode = 9;
              initialDraw = true;
              displayNeedsUpdate = true;
              display.displayClear();
              display.getGraphicObject()->clear();
              SerialBT.println("Timer started");
            }
          }
        }
      }
    }
    else if (input == "timer(off)") {
      stopwatchRunning = false;
      stopwatchOver = false;
      resetToClockMode();
      SerialBT.println("Timer turned off");
    }
    else if (input.startsWith("exam(")) {
      int startIdx = input.indexOf('(') + 1;
      int endIdx = input.indexOf(')', startIdx);
      if (endIdx != -1) {
        String examStr = input.substring(startIdx, endIdx);
        int toIdx = examStr.indexOf(" to ");
        if (toIdx != -1) {
          String startStr = examStr.substring(0, toIdx);
          String endStr = examStr.substring(toIdx + 4);
          int colonIdxStart = startStr.indexOf(':');
          String startAMPM = startStr.substring(startStr.length() - 2);
          String startHH = startStr.substring(0, colonIdxStart);
          String startMM = startStr.substring(colonIdxStart + 1, startStr.length() - 2);
          int colonIdxEnd = endStr.indexOf(':');
          String endAMPM = endStr.substring(endStr.length() - 2);
          String endHH = endStr.substring(0, colonIdxEnd);
          String endMM = endStr.substring(colonIdxEnd + 1, endStr.length() - 2);
          uint8_t startH = startHH.toInt();
          uint8_t startM = startMM.toInt();
          uint8_t endH = endHH.toInt();
          uint8_t endM = endMM.toInt();
          if (startAMPM == "AM") {
            examStartHour = (startH == 12) ? 0 : startH;
          } else {
            examStartHour = (startH == 12) ? 12 : startH + 12;
          }
          if (endAMPM == "AM") {
            examEndHour = (endH == 12) ? 0 : endH;
          } else {
            examEndHour = (endH == 12) ? 12 : endH + 12;
          }
          examStartMin = startM;
          examEndMin = endM;
          if (examStartHour <= 23 && examStartMin <= 59 && examEndHour <= 23 && examEndMin <= 59) {
            examEnabled = true;
            examStarted = false;
            saveExamToEEPROM();
            resetToClockMode();
            SerialBT.println("Exam mode set");
          }
        }
      }
    }
    else if (input == "exam(off)") {
      examEnabled = false;
      examStarted = false;
      examAlertActive = false;
      saveExamToEEPROM();
      resetToClockMode();
      SerialBT.println("Exam mode turned off");
    }
    else if (input == "Info(on)") {
      // Directly activate INFO mode regardless of current mode
      styleModeActive = false;
      textEffectMode = false;
      specificAnimationMode = false;
      daftPunkMode = false;
      clockMode = false;
      
      mode = 18;
      infoModeStartTime = millis();
      infoDisplayState = 0;
      infoModeNeedsUpdate = true;
      initialDraw = true;
      displayNeedsUpdate = true;
      display.displayClear();
      display.getGraphicObject()->clear();
      
      Serial.println("INFO Mode activated via Bluetooth");
      SerialBT.println("INFO Mode activated");
    }
    else if (input.startsWith("buzzer(")) {
      int startIdx = input.indexOf('(') + 1;
      int endIdx = input.indexOf(')', startIdx);
      if (endIdx != -1) {
        String buzStr = input.substring(startIdx, endIdx);
        if (buzStr == "on") {
          buzzerEnabled = true;
          SerialBT.println("Buzzer turned ON");
        } else if (buzStr == "off") {
          buzzerEnabled = false;
          stopBuzzer();
          SerialBT.println("Buzzer turned OFF");
        }
      }
    }
    else if (input == "settings") {
      Serial.println("\n=== CURRENT SETTINGS ===");
      Serial.print("Global Brightness: ");
      Serial.println(currentGlobalBrightness);
      Serial.print("Global Speed: ");
      Serial.println(currentGlobalSpeed > 0 ? currentGlobalSpeed : 0);
      Serial.print("Current Effective Speed: ");
      Serial.println(getEffectiveSpeed());
      Serial.print("Clock Status: ");
      Serial.println(clockOff ? "OFF" : "ON");
      if (clockOff && clockOffUntil > 0) {
        DateTime turnOnTime = DateTime(clockOffUntil);
        Serial.print("Clock will turn on at: ");
        Serial.print(turnOnTime.hour());
        Serial.print(":");
        if (turnOnTime.minute() < 10) Serial.print("0");
        Serial.println(turnOnTime.minute());
      }
      Serial.println("======================");
      
      SerialBT.println("\n=== CURRENT SETTINGS ===");
      SerialBT.print("Global Brightness: ");
      SerialBT.println(currentGlobalBrightness);
      SerialBT.print("Global Speed: ");
      SerialBT.println(currentGlobalSpeed > 0 ? currentGlobalSpeed : 0);
      SerialBT.print("Current Effective Speed: ");
      SerialBT.println(getEffectiveSpeed());
      SerialBT.print("Clock Status: ");
      SerialBT.println(clockOff ? "OFF" : "ON");
      if (clockOff && clockOffUntil > 0) {
        DateTime turnOnTime = DateTime(clockOffUntil);
        SerialBT.print("Clock will turn on at: ");
        SerialBT.print(turnOnTime.hour());
        SerialBT.print(":");
        if (turnOnTime.minute() < 10) SerialBT.print("0");
        SerialBT.println(turnOnTime.minute());
      }
      SerialBT.println("======================");
    }
    else if (input == "help") {
      SerialBT.println("\n=== AVAILABLE COMMANDS ===");
      SerialBT.println("clock off - Turn display off completely");
      SerialBT.println("clock off(03:45) - Turn display off for 3h 45m");
      SerialBT.println("clock on - Turn display back on");
      SerialBT.println("style(0) - Text scrolling");
      SerialBT.println("style(1) - Daft Punk Animation Sequence");
      SerialBT.println("style(2-20) - Various animations");
      SerialBT.println("textstyle(1-27) [text] - Text effects");
      SerialBT.println("  textstyle(26) - Static LCD text");
      SerialBT.println("  textstyle(27) - Scrolling LCD text");
      SerialBT.println("time(1) - Real Time Clock");
      SerialBT.println("bright(0-15) - Set brightness");
      SerialBT.println("speed(10-5000) - Set animation speed");
      SerialBT.println("Info(on) - Activate INFO Mode");
      SerialBT.println("passwordchange - Change password");
      SerialBT.println("settings - Show current settings");
      SerialBT.println("logout - Logout and require password again");
      SerialBT.println("help - Show this help message");
      SerialBT.println("======================");
    }
    else if (input == "logout" || input == "disconnect") {
      // Manual logout command
      passwordEntered = false;
      initialConnectionDone = false;
      passwordAsked = false;
      passwordChangeState = PASSWORD_CHANGE_NONE;
      SerialBT.println("🔒 Logged out. Password required for next connection.");
      Serial.println("User logged out manually");
    }
    else {
    // Regular text message for style(0)
    daftPunkMode = false;
    specificAnimationMode = false;
    textEffectMode = false;
    clockMode = false;
    styleModeActive = true;
    
    // style(0) এর জন্য text কপি করুন
    strcpy(newMessage, input.c_str());
    newMessageAvailable = true;
    
    // 🔹 RPT mode-এর জন্যও save করুন
    strcpy(lastSavedText, input.c_str());
    saveLastTextToEEPROM();
    textSavedFlag = true;
    
    resetMatrix();
    
    uint16_t defaultSpeed = defaultStyleSpeeds[0];
    uint16_t actualSpeed = getEffectiveSpeed();
    
    Serial.print("style(0): Text set to: ");
    Serial.print(input);
    Serial.print(" - Default Speed: ");
    Serial.print(defaultSpeed);
    Serial.print("ms, Current Speed: ");
    Serial.println(actualSpeed);
    
    SerialBT.print("style(0): Text set to: ");
    SerialBT.print(input);
    SerialBT.print(" - Default Speed: ");
    SerialBT.print(defaultSpeed);
    SerialBT.print("ms, Current Speed: ");
    SerialBT.println(actualSpeed);
}
  }
}

// ========== SETUP ==========
void setup()
{
  Serial.begin(115200);
  Serial.println("\n=== SYSTEM STARTING ===");

  Wire.begin();
  EEPROM.begin(512);

  // Load saved settings from EEPROM
  loadAlarmFromEEPROM();
  loadExamFromEEPROM();
  loadGlobalSettingsFromEEPROM();
  loadPasswordFromEEPROM();
  loadHourFormatFromEEPROM();
   loadLastTextFromEEPROM();
loadAllSpeedsFromEEPROM();

  Serial.print("Loaded hour format: ");
  Serial.println(use12HourFormat ? "12-hour" : "24-hour");
  Serial.print("Loaded examEnabled: ");
  Serial.println(examEnabled);
  Serial.print("Loaded examStarted: ");
  Serial.println(examStarted);
  Serial.print("Exam Time: ");
  Serial.print(examStartHour);
  Serial.print(":");
  Serial.print(examStartMin);
  Serial.print(" to ");
  Serial.print(examEndHour);
  Serial.print(":");
  Serial.println(examEndMin);
  Serial.print("Stored Password: ");
  Serial.println(storedPassword);

  // Initialize RTC
  if (!rtc.begin())
  {
    while (1)
    {
      tone(BUZZER_PIN, 1500, 200);
      delay(1000);
    }
  }
  if (rtc.lostPower())
  {
    // rtc.adjust(DateTime(F(__DATE__), F(__TIME__)));
  }

  now = rtc.now();

  // Load clock off status
  loadClockOffStatus();
  
  // Check if clock should be off
  if (clockOffUntil > 0) {
    if (clockOffUntil > (unsigned long)now.unixtime()) {
      clockOff = true;
      Serial.println("Clock is OFF (scheduled)");
    } else {
      // Time has passed, turn clock back on
      clockOff = false;
      clockOffUntil = 0;
      saveClockOffStatus();
      Serial.println("Clock turned ON (schedule expired)");
    }
  }

  // Initialize Display
  display.begin();
  display.setSpeed(0);
  display.setPause(0);
  display.setTextAlignment(PA_CENTER);
  display.setIntensity(currentGlobalBrightness);
  display.displayClear();

  // Power on beeps (only if clock is on)
  if (!clockOff) {
    for (int i = 0; i < 2; i++)
    {
      beep(BEEP_SECOND_FREQ, 100);
      delay(200);
    }
  }

  // Initialize graphic animation function pointers
  graphicAnimations[2] = graphicSpectrum1;
  graphicAnimations[3] = graphicSpectrum2;
  graphicAnimations[4] = graphicHearts;
  graphicAnimations[5] = graphicFade;
  graphicAnimations[6] = graphicScanner;
  graphicAnimations[7] = graphicSnake;
  graphicAnimations[8] = graphicMidline2;
  graphicAnimations[9] = graphicHeartbeat;
  graphicAnimations[10] = graphicSinewave;
  graphicAnimations[11] = graphicWiper;
  graphicAnimations[12] = graphicScanner;
  graphicAnimations[13] = graphicPacman;
  graphicAnimations[14] = graphicBounceBall;
  graphicAnimations[15] = graphicArrowScroll;
  graphicAnimations[16] = graphicArrowRotate;
  graphicAnimations[17] = graphicScroller;
  graphicAnimations[18] = graphicSpaceInvader;
  graphicAnimations[19] = graphicRandom;
  graphicAnimations[20] = graphicEyes;

  // CRITICAL FIX: Check exam status
  if (examEnabled)
  {
    uint32_t currentMinute = now.hour() * 60 + now.minute();
    uint32_t examStartMinute = examStartHour * 60 + examStartMin;
    uint32_t examEndMinute = examEndHour * 60 + examEndMin;

    if (examEndMinute < examStartMinute)
    {
      examEndMinute += 1440;
      if (currentMinute < (examStartMinute % 1440))
      {
        currentMinute += 1440;
      }
    }

    Serial.print("Current minute: ");
    Serial.println(currentMinute);
    Serial.print("Exam start minute: ");
    Serial.println(examStartMinute);
    Serial.print("Exam end minute: ");
    Serial.println(examEndMinute);

    if (currentMinute >= examStartMinute && currentMinute < examEndMinute)
    {
      Serial.println("Exam is ACTIVE - Showing Exam-ON");
      if (!clockOff) {
        display.setTextAlignment(PA_CENTER);
        display.print("Exam-ON");
        delay(1000);
        display.displayClear();
      }
      examStarted = true;
    }
    else if (currentMinute >= examEndMinute)
    {
      Serial.println("Exam has ENDED - Disabling exam mode");
      examEnabled = false;
      examStarted = false;
      saveExamToEEPROM();
      initialDraw = true;
    }
    else
    {
      Serial.println("Exam is SCHEDULED - Showing Exam-ON");
      if (!clockOff) {
        display.setTextAlignment(PA_CENTER);
        display.print("Exam-ON");
        delay(1000);
        display.displayClear();
      }
      examStarted = false;
    }
  }
  else
  {
    Serial.println("Exam mode is DISABLED");
  }

  // Show alarm status if enabled
  if (alarmEnabled && !clockOff)
  {
    display.setTextAlignment(PA_CENTER);
    display.print("Alarm-ON");
    delay(1000);
    display.displayClear();
  }

  // Pin Setup
  pinMode(BUZZER_PIN, OUTPUT);
  pinMode(MODE_SELECT_PIN, INPUT_PULLUP);
  pinMode(SET_CONFIRM_PIN, INPUT_PULLUP);
  pinMode(INCREASE_PIN, INPUT_PULLUP);
  pinMode(DECREASE_PIN, INPUT_PULLUP);
  pinMode(DISCARD_PIN, INPUT_PULLUP);
  pinMode(BEEP_SWITCH_PIN, INPUT_PULLUP);
  pinMode(HOUR_FORMAT_SWITCH_PIN, INPUT_PULLUP);
  
  // Initialize IR Receiver
  pinMode(IR_RECEIVER_PIN, INPUT);
  IrReceiver.begin(IR_RECEIVER_PIN, ENABLE_LED_FEEDBACK);
  Serial.println("IR Remote initialized (NEC Protocol)");

  // Bluetooth Setup
  SerialBT.begin("ESP32Clock");

  now = rtc.now();
  lastSecondBeeped = now.second();

  // Read initial temperature
  temperature = rtc.getTemperature();
  lastTempRead = millis();

  // Initialize password system - ALWAYS require password on connection
  passwordAsked = false;
  passwordEntered = false;
  initialConnectionDone = false;
  btConnected = false;
  passwordChangeState = PASSWORD_CHANGE_NONE;
  
  // Initialize IR variables
  powerCycleState = 0;
  buzzerIRState = true;
  
  Serial.println("=== SETUP COMPLETE ===");
  Serial.println("Password System: EVERY connection requires password");
  Serial.println("Type 'logout' to manually require password again");
  Serial.println("Default password: admin123@");
  Serial.println("Use 'passwordchange' command to change password");
  Serial.print("Initial Hour Format: ");
  Serial.println(use12HourFormat ? "12-hour" : "24-hour");
  Serial.print("Hour Format Switch State: ");
  Serial.println(digitalRead(HOUR_FORMAT_SWITCH_PIN) ? "HIGH (24h)" : "LOW (12h)");
  Serial.println("IR Remote Ready - Commands:");
  Serial.println("  POWER: Clock ON → 24h → OFF → ON (cycle)");
  Serial.println("  MODE: Mode select");
  Serial.println("  MUTE: Buzzer toggle");
  Serial.println("  HOLD: Set/Confirm");
  Serial.println("  PREV/NEXT: Adjust speed/values");
  Serial.println("  EQ: Info mode");
  Serial.println("  VOL+/VOL-: Brightness control");
  Serial.println("  RPT: Increase style number");
  Serial.println("  U/SD: Discard/Reset");
  Serial.println("  0-9: Set alarm/timer/exam times");
}
// ========== MAIN LOOP ==========
void loop()
{
  updateTimeWithPreciseBeep();
  updateBuzzer();
  handleButtons();
  handleBluetooth(); // Modified to handle reconnections without password
    handleIRRemote();
  
  // Check if clock off timeout has expired
  checkClockOffTimeout();

  // Ask for password only on first connection
  if (!initialConnectionDone && SerialBT.hasClient() && !passwordAsked) {
    askForPassword();
  }
 static unsigned long lastSpeedDebug = 0;
  if (millis() - lastSpeedDebug > 1000) {
    lastSpeedDebug = millis();
    if (styleModeActive) {
      Serial.print("LOOP - StyleModeActive: Yes, CurrentSpeed: ");
      Serial.print(currentGlobalSpeed);
      Serial.print("ms, Effective: ");
      Serial.print(getEffectiveSpeed());
      Serial.print("ms, SpeedChanged: ");
      Serial.println(speedChanged ? "Yes" : "No");
    }
  }

  if (bufferIndex > 0 && millis() - lastDigitTime > DIGIT_TIMEOUT) {
    processDigitBuffer(); // Process single digit if timeout
  }


  static unsigned long lastUpdate = 0;
  
  // Use a faster update rate for stopwatch/colon animation
  if (millis() - lastUpdate >= 50)
  {
    lastUpdate = millis();
    
    // Only check alarms/timers if not in style mode and clock is on
    if (!styleModeActive && !clockOff) {
      checkAlarm();
      if (mode == 9) {
        updateStopwatch();
      }
      else if (mode == 0 && stopwatchRunning) {
        updateStopwatch();
      }
      checkExamEvents();
      updateExamAlert();
      handleTimeOverTimeout();
    }
  }


 static unsigned long lastButtonCheck = 0;
  if (millis() - lastButtonCheck > 100) {
    lastButtonCheck = millis();
    
    // যদি SET/CONFIRM বাটন চাপা হয় (RPT mode-এ থাকলে)
    if (rptModeActive && digitalRead(SET_CONFIRM_PIN) == LOW) {
      delay(50); // Debounce
      while(digitalRead(SET_CONFIRM_PIN) == LOW); // Wait for release
      
      // পরের textstyle দেখান
      activateRPTTextStyle();
      beep(BEEP_BUTTON_FREQ, 30);
    }
    
    // DISCARD বাটন চাপলে RPT mode বন্ধ করুন
    if (rptModeActive && digitalRead(DISCARD_PIN) == LOW) {
      delay(50);
      while(digitalRead(DISCARD_PIN) == LOW);
      
      rptModeActive = false;
      resetToClockMode();
      beep(BEEP_BUTTON_FREQ, 100);
      Serial.println("RPT mode deactivated");
    }
  }

// Handle LCD Scrolling for textstyle(27)
if (styleModeActive && textEffectMode && currentTextStyle == 27) {
    // সরাসরি effective speed ব্যবহার করুন (no mapping)
    lcdScrollSpeed = getEffectiveSpeed();
    
    // শুধু minimum/maximum limit দিন (optional)
    lcdScrollSpeed = constrain(lcdScrollSpeed, 10, 5000);
    
    // Debug output
    static unsigned long lastDebug = 0;
    if (millis() - lastDebug > 3000) {
        lastDebug = millis();
        Serial.print("📊 LCD Scrolling: ");
        Serial.print("Speed=");
        Serial.print(lcdScrollSpeed);
        Serial.print("ms, Position=");
        Serial.print(lcdScrollPosition);
        Serial.print(", Text='");
        Serial.print(newMessage);
        Serial.println("'");
    }
    
    // Handle scrolling animation
    if (millis() - lastLCDScroll >= lcdScrollSpeed) {
        lastLCDScroll = millis();
        lcdScrollPosition++;
        
        // Calculate text width
        int textWidth = strlen(newMessage) * 7;
        
        // Reset scroll position when text has completely scrolled off
        if (lcdScrollPosition > (textWidth + TOTAL_COLS)) {
            lcdScrollPosition = 0;
        }
        
        drawLCDScrollingText(newMessage, lcdScrollPosition);
    }
}
  // --- DISPLAY CONTROL ---
  if (clockOff) {
    // Clock is off - display nothing
    clearDisplayCompletely();
  }
  else if (styleModeActive) {
    // STYLE MODES
    if (clockMode) {
      runClockMode();
    } 
    else if (textEffectMode && currentTextStyle == 27) {
      // LCD Scrolling text - already handled above
    } 
    else if (textEffectMode && currentTextStyle == 26) {
      // LCD Static text - draw once and keep it
      if (newMessageAvailable) {
        display.displayClear();
        display.getGraphicObject()->clear();
        drawLCDStaticText(newMessage);
        newMessageAvailable = false;
        
        // Debug output
        Serial.print("LCD Static Text Displayed: ");
        Serial.println(newMessage);
      }
      // Don't do anything else - text stays static
      // No display.displayAnimate() calls here
    } 
    else if (textEffectMode) {
      runTextEffect();
    } 
    else if (specificAnimationMode) {
      runSpecificAnimation();
    } 
    else if (daftPunkMode) {
      runDaftPunkAnimations();
    } 
    else {
      scrollText(); // style(0)
    }
  }
  else if (mode == 0) {
    // Default 6-digit clock mode
    if (examAlertActive) {
      if (!alertDisplayed) {
        drawCustomText(examAlertMessage);
        alertDisplayed = true;
      }
    } else {
      if (alertDisplayed) {
        initialDraw = true;
        alertDisplayed = false;
      }
      updateDisplayedClockTime();
    }
  }
  else if (mode == 9) {
    // Stopwatch Running (Custom Digits)
    // updateStopwatch handles the drawing
  }
  else if (mode == 10 || mode == 11) {
    // Time Over modes - CONSTANT BEEP with blinking TIME UP
    updateTimeOverDisplay();
    display.displayAnimate();
  }
  else if (mode == 18) {
    // INFO Mode - Date/Time/Day/Temperature cycle
    updateInfoModeDisplay();
  }
  else if (mode == 19) {
    // Bluetooth Text Mode
    if (initialDraw) {
      updateBluetoothTextDisplay();
      initialDraw = false;
    }
    if (display.displayAnimate()) {
      display.displayReset();
    }
  }
  else {
    // Text-based modes (Alarm Menu, Stopwatch Menu, Set Modes)
    if (displayNeedsUpdate || initialDraw) {
      updateTextDisplay();
    }
    display.displayAnimate();
  }

  delay(10);
} 
