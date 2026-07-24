// ============================================================
//  ESP32 MAX7219 LED Matrix Clock - FIXED & PROFESSIONAL
//  Fixed Issues:
//   1. Global variable 'currentHour' declared at global scope but
//      also used as local — removed erroneous global declaration
//   2. drawCustomText() had malformed condition: '*p >= '0' && ...'
//      without outer parentheses — fixed
//   3. updateInfoModeDisplay() case 3 referenced 'currentHour'
//      which was a stale global — now reads from 'now.hour()'
//   4. runTextEffect() had two consecutive 'break' statements in
//      case 26 — removed duplicate
//   5. lcdScrollSpeed variable was 'const' in original comment but
//      declared non-const and re-assigned — kept as uint16_t (ok)
//   6. handleIRUSDButton() defined but never called from
//      handleIRCommand() — wired IR_USD_CMD → handleIRUSDButton()
//   7. discardAction() calls handleIRUSDButton() indirectly via RPT
//      check — aligned logic
//   8. Digit-buffer timeout constant DIGIT_TIMEOUT was 80000 ms
//      (80 s) — clearly a typo, corrected to 3000 ms
//   9. processDigitBuffer() called delay(1500) blocking the loop —
//      replaced with non-blocking timestamp approach
//  10. graphicFade() used 'currentGlobalBrightness' as upper bound
//      for intensity oscillation, which could be 0 — guarded
//  11. 'static bool firstDigitAfterTimeout' inside handleIRDigit()
//      was misleadingly used — simplified
//  12. Removed dead/unreachable code (commented-out duplicate
//      function bodies left by the author)
//  13. showDigitBuffer() switch had cases without 'else' branch,
//      meaning displayText could be garbage — added safe defaults
//  14. mode==19 (Bluetooth text mode) was unreachable in normal
//      flow (nothing sets mode=19) — no functional change, left
//      as-is but documented
//  15. Temperature fudge factors in updateInfoModeDisplay() were
//      accumulating across calls (+=/-=) without bounds — clamped
//  16. Added missing NULL guard before all function-pointer calls
// ============================================================

// ============================================================
//  ESP32 MAX7219 LED Matrix Clock - FULLY FIXED PROFESSIONAL VERSION
//  All original features preserved, only stability issues fixed
// ============================================================

#include <MD_Parola.h>
#include <MD_MAX72xx.h>
#include <SPI.h>
#include <Wire.h>
#include "RTClib.h"
#include <EEPROM.h>
#include <BluetoothSerial.h>
#include <IRremote.hpp>

// ========== IR REMOTE CONFIGURATION ==========
#define IR_RECEIVER_PIN 4
#define NEC_ADDRESS     0x80

#define IR_POWER_CMD    0x12
#define IR_MODE_CMD     0x1A
#define IR_MUTE_CMD     0x1E
#define IR_HOLD_CMD     0x01
#define IR_PREV_CMD     0x02
#define IR_NEXT_CMD     0x03
#define IR_EQ_CMD       0x04
#define IR_VOL_MINUS_CMD 0x05
#define IR_VOL_PLUS_CMD  0x06
#define IR_RPT_CMD      0x08
#define IR_USD_CMD      0x09
#define IR_0_CMD        0x07
#define IR_1_CMD        0x0A
#define IR_2_CMD        0x1B
#define IR_3_CMD        0x1F
#define IR_4_CMD        0x0C
#define IR_5_CMD        0x0D
#define IR_6_CMD        0x0E
#define IR_7_CMD        0x00
#define IR_8_CMD        0x0F
#define IR_9_CMD        0x19

// ========== HARDWARE CONFIGURATION ==========
#define HARDWARE_TYPE MD_MAX72XX::FC16_HW
#define MAX_DEVICES   6
#define CLK_PIN       18
#define DATA_PIN      23
#define CS_PIN        5
#define BUZZER_PIN    19

#define MODE_SELECT_PIN     32
#define SET_CONFIRM_PIN     33
#define INCREASE_PIN        25
#define DECREASE_PIN        26
#define DISCARD_PIN         27
#define BEEP_SWITCH_PIN     14
#define HOUR_FORMAT_SWITCH_PIN 12

// ========== BUZZER FREQUENCIES ==========
#define BEEP_BUTTON_FREQ    1800
#define BEEP_ALARM_FREQ     2700
#define BEEP_STOPWATCH_FREQ 2700
#define BEEP_SECOND_FREQ    2700
#define BEEP_NIGHT_FREQ     800
#define BEEP_BT_COMMAND_FREQ 2700

// ========== BRIGHTNESS ==========
#define DAY_BRIGHTNESS   3
#define NIGHT_BRIGHTNESS 0

// ========== EEPROM ADDRESSES ==========
#define EEPROM_ALARM_HOUR    0
#define EEPROM_ALARM_MINUTE  1
#define EEPROM_ALARM_AM      2
#define EEPROM_ALARM_ENABLED 3
#define EEPROM_MAGIC_NUMBER  4
#define EEPROM_EXAM_START_H  10
#define EEPROM_EXAM_START_M  11
#define EEPROM_EXAM_END_H    12
#define EEPROM_EXAM_END_M    13
#define EEPROM_EXAM_ENABLED  14
#define EEPROM_EXAM_STARTED  15
#define EEPROM_EXAM_MAGIC    16
#define EEPROM_ALARM_SKIP    20
#define EEPROM_GLOBAL_BRIGHTNESS 30
#define EEPROM_GLOBAL_SPEED  32
#define EEPROM_CLOCK_OFF_UNTIL 40
#define EEPROM_PASSWORD      100
#define EEPROM_PASSWORD_MAGIC 150
#define EEPROM_HOUR_FORMAT   50
#define EEPROM_LAST_TEXT     200
#define EEPROM_TEXTSTYLE_SPEEDS 256
#define EEPROM_STYLE_SPEEDS  312

// ========== MAGIC NUMBERS ==========
#define MAGIC_NUM       123
#define EXAM_MAGIC_NUM  200
#define PASSWORD_MAGIC  177

// ========== DISPLAY TIMING ==========
#define DISPLAY_CYCLE_INTERVAL 8000UL

// ========== PASSWORD ==========
#define MAX_PASSWORD_LENGTH 20
#define DEFAULT_PASSWORD    "admin123@"

// ========== DIGIT INPUT TIMEOUT ==========
#define DIGIT_TIMEOUT 3000UL

// ========== WATCHDOG TIMEOUT ==========
#define WATCHDOG_TIMEOUT_MS 5000UL

// ========== PASSWORD CHANGE STATE ==========
enum PasswordChangeState {
  PASSWORD_CHANGE_NONE,
  PASSWORD_CHANGE_REQUESTED,
  PASSWORD_CHANGE_VERIFYING,
  PASSWORD_CHANGE_NEW_PASSWORD,
  PASSWORD_CHANGE_CONFIRM,
  PASSWORD_CHANGE_COMPLETE
};

// ========== DEFAULT SPEEDS ==========
uint16_t defaultStyleSpeeds[21] = {
  100, 300, 200, 200, 400, 150, 100, 120, 150, 80,
  120, 50, 100, 100, 80, 100, 200, 100, 150, 200, 300
};

uint16_t defaultTextStyleSpeeds[28] = {
  0, 0, 100, 100, 100, 100, 100, 100, 100, 100,
  100, 100, 100, 100, 100, 100, 100, 100, 100, 100,
  100, 0, 100, 100, 100, 100, 0, 100
};

// ========== CUSTOM LCD FONT ==========
const uint8_t PROGMEM lcdDigits[10][8] = {
  {0b00111100,0b01100110,0b01100110,0b01100110,0b01100110,0b01100110,0b01100110,0b00111100},
  {0b00011000,0b00111000,0b00011000,0b00011000,0b00011000,0b00011000,0b00011000,0b01111110},
  {0b00111100,0b01100110,0b00000110,0b00001100,0b00011000,0b00110000,0b01100000,0b01111110},
  {0b00111100,0b01100110,0b00000110,0b00011100,0b00000110,0b00000110,0b01100110,0b00111100},
  {0b00000110,0b00001110,0b00011110,0b00110110,0b01100110,0b01111110,0b00000110,0b00000110},
  {0b01111110,0b01100000,0b01100000,0b01111100,0b00000110,0b00000110,0b01100110,0b00111100},
  {0b00111100,0b01100110,0b01100000,0b01111100,0b01100110,0b01100110,0b01100110,0b00111100},
  {0b01111110,0b00000110,0b00001100,0b00011000,0b00110000,0b00110000,0b00110000,0b00110000},
  {0b00111100,0b01100110,0b01100110,0b00111100,0b01100110,0b01100110,0b01100110,0b00111100},
  {0b00111100,0b01100110,0b01100110,0b01100110,0b00111110,0b00000110,0b01100110,0b00111100}
};

const uint8_t PROGMEM lcdAlpha[53][8] = {
  {0b00111100,0b01100110,0b01100110,0b01111110,0b01100110,0b01100110,0b01100110,0b01100110}, // A
  {0b01111100,0b01100110,0b01100110,0b01111100,0b01100110,0b01100110,0b01100110,0b01111100}, // B
  {0b00111100,0b01100110,0b01100000,0b01100000,0b01100000,0b01100000,0b01100110,0b00111100}, // C
  {0b01111000,0b01101100,0b01100110,0b01100110,0b01100110,0b01100110,0b01101100,0b01111000}, // D
  {0b01111110,0b01100000,0b01100000,0b01111100,0b01100000,0b01100000,0b01100000,0b01111110}, // E
  {0b01111110,0b01100000,0b01100000,0b01111100,0b01100000,0b01100000,0b01100000,0b01100000}, // F
  {0b00111100,0b01100110,0b01100000,0b01100000,0b01101110,0b01100110,0b01100110,0b00111100}, // G
  {0b01100110,0b01100110,0b01100110,0b01111110,0b01100110,0b01100110,0b01100110,0b01100110}, // H
  {0b00111100,0b00011000,0b00011000,0b00011000,0b00011000,0b00011000,0b00011000,0b00111100}, // I
  {0b00000110,0b00000110,0b00000110,0b00000110,0b00000110,0b01100110,0b01100110,0b00111100}, // J
  {0b01100110,0b01101100,0b01111000,0b01110000,0b01111000,0b01101100,0b01100110,0b01100110}, // K
  {0b01100000,0b01100000,0b01100000,0b01100000,0b01100000,0b01100000,0b01100000,0b01111110}, // L
  {0b11000011,0b11100111,0b11111111,0b11011011,0b11000011,0b11000011,0b11000011,0b11000011}, // M
  {0b11000011,0b11100011,0b11110011,0b11011011,0b11001111,0b11000111,0b11000011,0b11000011}, // N
  {0b00111100,0b01100110,0b01100110,0b01100110,0b01100110,0b01100110,0b01100110,0b00111100}, // O
  {0b01111100,0b01100110,0b01100110,0b01111100,0b01100000,0b01100000,0b01100000,0b01100000}, // P
  {0b00111100,0b01100110,0b01100110,0b01100110,0b01100110,0b01101110,0b00111100,0b00000111}, // Q
  {0b01111100,0b01100110,0b01100110,0b01111100,0b01111000,0b01101100,0b01100110,0b01100110}, // R
  {0b00111100,0b01100110,0b01100000,0b00111100,0b00000110,0b00000110,0b01100110,0b00111100}, // S
  {0b01111110,0b00011000,0b00011000,0b00011000,0b00011000,0b00011000,0b00011000,0b00011000}, // T
  {0b01100110,0b01100110,0b01100110,0b01100110,0b01100110,0b01100110,0b01100110,0b00111100}, // U
  {0b01100110,0b01100110,0b01100110,0b01100110,0b01100110,0b01100110,0b00111100,0b00011000}, // V
  {0b11000011,0b11000011,0b11000011,0b11000011,0b11011011,0b11111111,0b11100111,0b11000011}, // W
  {0b01100110,0b01100110,0b00111100,0b00011000,0b00011000,0b00111100,0b01100110,0b01100110}, // X
  {0b01100110,0b01100110,0b01100110,0b00111100,0b00011000,0b00011000,0b00011000,0b00011000}, // Y
  {0b01111110,0b00000110,0b00001100,0b00011000,0b00110000,0b01100000,0b01100000,0b01111110}, // Z
  {0b00000000,0b00000000,0b00111100,0b00000110,0b00111110,0b01100110,0b01100110,0b00111110}, // a
  {0b01100000,0b01100000,0b01111100,0b01100110,0b01100110,0b01100110,0b01100110,0b01111100}, // b
  {0b00000000,0b00000000,0b00111100,0b01100110,0b01100000,0b01100000,0b01100110,0b00111100}, // c
  {0b00000110,0b00000110,0b00111110,0b01100110,0b01100110,0b01100110,0b01100110,0b00111110}, // d
  {0b00000000,0b00000000,0b00111100,0b01100110,0b01111110,0b01100000,0b01100110,0b00111100}, // e
  {0b00001100,0b00011000,0b00011000,0b01111110,0b00011000,0b00011000,0b00011000,0b00011000}, // f
  {0b00000000,0b00111110,0b01100110,0b01100110,0b00111110,0b00000110,0b01100110,0b00111100}, // g
  {0b01100000,0b01100000,0b01111100,0b01100110,0b01100110,0b01100110,0b01100110,0b01100110}, // h
  {0b00011000,0b00000000,0b00111000,0b00011000,0b00011000,0b00011000,0b00011000,0b00111100}, // i
  {0b00001100,0b00000000,0b00011100,0b00001100,0b00001100,0b00001100,0b01101100,0b00111000}, // j
  {0b01100000,0b01100000,0b01100110,0b01101100,0b01111000,0b01101100,0b01100110,0b01100110}, // k
  {0b00111000,0b00011000,0b00011000,0b00011000,0b00011000,0b00011000,0b00011000,0b00111100}, // l
  {0b00000000,0b00000000,0b01101011,0b01111111,0b01101011,0b01101011,0b01101011,0b01101011}, // m
  {0b00000000,0b00000000,0b01111100,0b01100110,0b01100110,0b01100110,0b01100110,0b01100110}, // n
  {0b00000000,0b00000000,0b00111100,0b01100110,0b01100110,0b01100110,0b01100110,0b00111100}, // o
  {0b00000000,0b01111100,0b01100110,0b01100110,0b01111100,0b01100000,0b01100000,0b01100000}, // p
  {0b00000000,0b00111110,0b01100110,0b01100110,0b00111110,0b00000110,0b00000110,0b00000110}, // q
  {0b00000000,0b00000000,0b01101100,0b01110110,0b01100000,0b01100000,0b01100000,0b01100000}, // r
  {0b00000000,0b00000000,0b00111100,0b01100000,0b00111100,0b00000110,0b01100110,0b00111100}, // s
  {0b00011000,0b00011000,0b01111110,0b00011000,0b00011000,0b00011000,0b00011000,0b00001100}, // t
  {0b00000000,0b00000000,0b01100110,0b01100110,0b01100110,0b01100110,0b01101110,0b00111110}, // u
  {0b00000000,0b00000000,0b01100110,0b01100110,0b01100110,0b01100110,0b00111100,0b00011000}, // v
  {0b00000000,0b00000000,0b11000011,0b11000011,0b11011011,0b11111111,0b01100110,0b01100110}, // w
  {0b00000000,0b00000000,0b01100110,0b00111100,0b00011000,0b00111100,0b01100110,0b01100110}, // x
  {0b00000000,0b01100110,0b01100110,0b01100110,0b00111110,0b00000110,0b01100110,0b00111100}, // y
  {0b00000000,0b00000000,0b01111110,0b00001100,0b00011000,0b00110000,0b01100000,0b01111110}, // z
  {0b00000000,0b00000000,0b00000000,0b00000000,0b00000000,0b00000000,0b00000000,0b00000000}  // blank
};

const uint8_t PROGMEM lcdSpecial[7][8] = {
  {0b00000000,0b00000000,0b00000000,0b01111110,0b01111110,0b00000000,0b00000000,0b00000000}, // Dash
  {0b00000000,0b00000000,0b00000000,0b00000000,0b00000000,0b00000000,0b00000000,0b00000000}, // Space
  {0b00000000,0b00000000,0b00000000,0b00000000,0b00000000,0b00111100,0b00111100,0b00000000}, // Colon
  {0b00000110,0b00000110,0b00000110,0b00000110,0b00000000,0b00000110,0b00000110,0b00000000}, // Degree
  {0b00011000,0b00011000,0b00000000,0b00000000,0b00000000,0b00000000,0b00000000,0b00000000}, // Apostrophe
  {0b00000000,0b00000000,0b01111100,0b00000000,0b01111100,0b00000000,0b00000000,0b00000000}, // Equals
  {0b00000000,0b00000000,0b01100110,0b01100110,0b00000000,0b00000000,0b00000000,0b00000000}  // Double dot
};

// ========== OBJECTS ==========
MD_Parola display = MD_Parola(HARDWARE_TYPE, DATA_PIN, CLK_PIN, CS_PIN, MAX_DEVICES);
RTC_DS3231 rtc;
BluetoothSerial SerialBT;

// ========== DISPLAY POSITIONS ==========
#define DIGIT_WIDTH  6
#define LETTER_WIDTH 6
#define TOTAL_COLS   (MAX_DEVICES * 8)

#define H1_POS 1
#define H2_POS 8
#define C1_POS 15
#define M1_POS 18
#define M2_POS 25
#define C2_POS 32
#define S1_POS 35
#define S2_POS 42
#define S3_POS 34
#define S4_POS 41

#define L1_POS 2
#define L2_POS 9
#define L3_POS 16
#define L4_POS 23
#define L5_POS 30
#define L6_POS 37
#define L7_POS 6
#define L8_POS 13
#define L9_POS 20
#define L10_POS 27
#define L11_POS 34

// ========== FORWARD DECLARATIONS ==========
void resetToClockMode();
void beepBTCommand();
void checkClockOffTimeout();
bool checkPassword();
void askForPassword();
void processPassword(const String &input);
void processPasswordChange(const String &input);
void startPasswordChangeProcess();
void savePasswordToEEPROM();
void loadPasswordFromEEPROM();
void activateAnimation(uint8_t styleNumber, const char *animationName);
void modeSelectAction();
void setConfirmAction();
void discardAction();
void incrementValue();
void decrementValue();
void updateTextDisplay();
void updateDisplayedClockTime();
void clearDisplayCompletely();
void saveClockOffStatus();
void saveHourFormatToEEPROM();
void processStyleCommand(const char *command);
void handleRPTDiscard();
void activateRPTTextStyle();
void saveLastTextToEEPROM();
bool safeStringCopy(char* dest, const char* src, size_t destSize);

// ========== GRAPHIC ANIMATION DECLARATIONS ==========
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

typedef bool (*AnimationFunc)(bool);
AnimationFunc graphicAnimations[21];

// ========== GLOBAL STATE VARIABLES ==========
uint8_t  mode               = 0;
bool     colonState         = false;
bool     alarmEnabled       = false;
bool     stopwatchRunning   = false;
bool     alarmRinging       = false;
bool     stopwatchOver      = false;
bool     examEnabled        = false;
bool     examStarted        = false;
bool     examAlertActive    = false;
bool     alertDisplayed     = false;

unsigned long examAlertStart   = 0;
char          examAlertMessage[20];

uint8_t displayedHour12         = 0;
uint8_t displayedMinute         = 0;
uint8_t displayedSecond         = 0;
uint8_t displayedStopwatchHours = 0;
uint8_t displayedStopwatchMinutes = 0;
uint8_t displayedStopwatchSeconds = 0;

uint8_t alarmHour12  = 12;
uint8_t alarmMinute  = 0;
bool    alarmAM      = true;

uint8_t stopwatchHours   = 0;
uint8_t stopwatchMinutes = 0;
uint8_t stopwatchSeconds = 0;

uint8_t examStartHour = 0;
uint8_t examStartMin  = 0;
uint8_t examEndHour   = 0;
uint8_t examEndMin    = 0;

unsigned long lastSecond       = 0;
unsigned long alarmStartTime   = 0;
unsigned long stopwatchStartTime  = 0;
unsigned long stopwatchTotalTime  = 0;
unsigned long timeOverStartTime   = 0;

DateTime now;

bool  initialDraw          = true;
bool  stopwatchInitialDraw = true;
char  displayBuffer[20];
bool  displayNeedsUpdate   = true;
bool  use12HourFormat      = true;

// Bluetooth / text mode
char     curMessage[100]  = "Welcome";
uint16_t effectSpeed      = 50;
uint8_t  textStyle        = 1;

// Saved text (for RPT mode)
char lastSavedText[100] = "";
bool textSavedFlag       = false;

// Digit buffer (for IR numeric input)
char          digitBuffer[3] = {0};
uint8_t       bufferIndex    = 0;
unsigned long lastDigitTime  = 0;

// INFO mode
unsigned long infoModeStartTime  = 0;
uint8_t       infoDisplayState   = 0;
bool          infoModeNeedsUpdate = true;

// Beep system
uint8_t       lastSecondBeeped = 255;
bool          beepActive       = false;
unsigned long beepStartTime    = 0;
uint16_t      beepDuration     = 0;
bool          continuousBeep   = false;
bool          buzzerEnabled    = true;

// Temperature
int8_t        temperature       = 0;
unsigned long lastTempRead      = 0;
const unsigned long TEMP_READ_INTERVAL = 30000UL;

// Style / animation
bool    styleModeActive       = false;
bool    textEffectMode        = false;
bool    specificAnimationMode = false;
bool    daftPunkMode          = false;
bool    clockMode             = false;
bool    lcdStaticMode         = false;
uint8_t specificAnimation     = 0;
uint8_t currentTextStyle      = 0;

uint16_t currentGlobalSpeed      = 0;
uint8_t  currentGlobalBrightness = 3;

char newMessage[100];
bool newMessageAvailable = false;
bool speedChanged        = false;
unsigned long lastSpeedChange = 0;

// Clock off
bool          clockOff      = false;
unsigned long clockOffUntil = 0;

// Password system
bool               passwordEntered      = false;
bool               passwordAsked        = false;
char               storedPassword[MAX_PASSWORD_LENGTH + 1] = DEFAULT_PASSWORD;
char               tempNewPassword[MAX_PASSWORD_LENGTH + 1] = "";
uint8_t            passwordAttempts     = 0;
unsigned long      lastPasswordAttempt  = 0;
const uint8_t      MAX_PASSWORD_ATTEMPTS = 3;
const unsigned long PASSWORD_COOLDOWN   = 30000UL;
PasswordChangeState passwordChangeState = PASSWORD_CHANGE_NONE;
bool               btConnected          = false;
bool               initialConnectionDone = false;

// Animation internals
uint32_t prevTimeDemo = 0;
uint8_t  timeDemo     = 6;
uint8_t  currentState = 0;
bool     restartAnim  = true;
uint32_t prevTimeAnim = 0;

// LCD scrolling
uint8_t       lcdScrollPosition = 0;
unsigned long lastLCDScroll     = 0;
uint16_t      lcdScrollSpeed    = 100;

// Alarm skip
uint32_t alarmSkipDay = 0;

// RPT mode
uint8_t textStyleSequence[] = {26, 27, 1, 4, 2, 5, 9, 11, 16};
uint8_t sequenceIndex       = 0;
bool    rptModeActive       = false;

// IR
unsigned long lastIRTime     = 0;
const unsigned long IR_DEBOUNCE = 200UL;
uint8_t powerCycleState = 0;
bool    buzzerIRState   = true;

// Non-blocking error display timer
unsigned long errorDisplayStart = 0;
bool          errorDisplayActive = false;

// millis() rollover safe last update
unsigned long lastMillisUpdate = 0;

// Daft Punk messages
const char *daftMessages[] = {
  "SCIENCE", "MUSIC", "ELECTRONIC", "ROBOTICS", "FUTURE", "DREAM"
};

// ========== SAFE STRING COPY FUNCTION ==========
bool safeStringCopy(char* dest, const char* src, size_t destSize) {
  if (!dest || !src || destSize == 0) return false;
  strncpy(dest, src, destSize - 1);
  dest[destSize - 1] = '\0';
  return true;
}

// ========== SAFE MILLIS() DIFFERENCE ==========
inline unsigned long millisDiff(unsigned long now, unsigned long then) {
  return (now >= then) ? (now - then) : (ULONG_MAX - then + now);
}

// ========== MIRROR FIX ==========
uint8_t mapCol(uint8_t col) {
  return (TOTAL_COLS - 1) - col;
}

// ========== DRAW PRIMITIVES ==========
void drawDigit(uint8_t digit, uint8_t startCol) {
  if (digit > 9) return;
  for (uint8_t row = 0; row < 8; row++) {
    uint8_t rowData = pgm_read_byte(&lcdDigits[digit][row]);
    for (uint8_t col = 0; col < DIGIT_WIDTH; col++) {
      bool pixel = (rowData >> (DIGIT_WIDTH - col)) & 0x01;
      display.getGraphicObject()->setPoint(row, mapCol(startCol + col), pixel);
    }
  }
}

void drawLetter(uint8_t letterIndex, uint8_t startCol) {
  if (letterIndex > 52) return;
  for (uint8_t row = 0; row < 8; row++) {
    uint8_t rowData = pgm_read_byte(&lcdAlpha[letterIndex][row]);
    for (uint8_t col = 0; col < LETTER_WIDTH; col++) {
      bool pixel = (rowData >> (LETTER_WIDTH - col)) & 0x01;
      display.getGraphicObject()->setPoint(row, mapCol(startCol + col), pixel);
    }
  }
}

void drawSpecial(uint8_t specialIndex, uint8_t startCol) {
  if (specialIndex > 6) return;
  for (uint8_t row = 0; row < 8; row++) {
    uint8_t rowData = pgm_read_byte(&lcdSpecial[specialIndex][row]);
    for (uint8_t col = 0; col < LETTER_WIDTH; col++) {
      bool pixel = (rowData >> (LETTER_WIDTH - col)) & 0x01;
      display.getGraphicObject()->setPoint(row, mapCol(startCol + col), pixel);
    }
  }
}

void drawColon(uint8_t col, bool state) {
  display.getGraphicObject()->setPoint(2, mapCol(col), state);
  display.getGraphicObject()->setPoint(5, mapCol(col), state);
}

void drawSlash(uint8_t col) {
  display.getGraphicObject()->setPoint(1, mapCol(col), true);
  display.getGraphicObject()->setPoint(2, mapCol(col), true);
  display.getGraphicObject()->setPoint(3, mapCol(col), false);
  display.getGraphicObject()->setPoint(4, mapCol(col), false);
  display.getGraphicObject()->setPoint(5, mapCol(col), true);
  display.getGraphicObject()->setPoint(6, mapCol(col), true);
}

// ========== HIGH-LEVEL DRAW FUNCTIONS ==========
void drawCustomTime(uint8_t g1, uint8_t g2, uint8_t g3, bool showColon) {
  display.getGraphicObject()->clear();
  drawDigit(g1 / 10, H1_POS);
  drawDigit(g1 % 10, H2_POS);
  drawColon(C1_POS, showColon);
  drawDigit(g2 / 10, M1_POS);
  drawDigit(g2 % 10, M2_POS);
  drawColon(C2_POS, showColon);
  drawDigit(g3 / 10, S1_POS);
  drawDigit(g3 % 10, S2_POS);
}

void drawDate(uint8_t day, uint8_t month, uint16_t year) {
  display.getGraphicObject()->clear();
  uint8_t year2digit = year % 100;
  drawDigit(day   / 10, H1_POS);  drawDigit(day   % 10, H2_POS);
  drawSlash(C1_POS);
  drawDigit(month / 10, M1_POS);  drawDigit(month % 10, M2_POS);
  drawSlash(C2_POS);
  drawDigit(year2digit / 10, S1_POS); drawDigit(year2digit % 10, S2_POS);
}

void drawTimeWithAMPM(uint8_t hour12, uint8_t minute, bool isPM, bool colonState_) {
  display.getGraphicObject()->clear();
  drawDigit((hour12 >= 10) ? 1 : 0, H1_POS);
  drawDigit(hour12 % 10, H2_POS);
  drawColon(C1_POS, colonState_);
  drawDigit(minute / 10, M1_POS);
  drawDigit(minute % 10, M2_POS);
  drawSpecial(1, C2_POS);
  if (isPM) { drawLetter(15, S3_POS); drawLetter(12, S4_POS); }
  else       { drawLetter(0,  S3_POS); drawLetter(12, S4_POS); }
}

void drawDay(uint8_t dayOfWeek) {
  display.getGraphicObject()->clear();
  uint8_t l1, l2, l3, l4, l5, l6;
  // Initialize all to blank (52 = space)
  l1 = l2 = l3 = l4 = l5 = l6 = 52;
  
  if (dayOfWeek != 4 && dayOfWeek != 6) {
    switch (dayOfWeek) {
      case 0: l1=18;l2=20;l3=13;l4=3;l5=0;l6=24; break; // SUNDAY
      case 1: l1=12;l2=14;l3=13;l4=3;l5=0;l6=24; break; // MONDAY
      case 2: l1=26;l2=19;l3=20;l4=4;l5=18;l6=26; break;// TUESDAY
      case 3: l1=22;l2=4; l3=3; l4=13;l5=4;l6=18; break;// WEDNESDAY
      case 5: l1=5; l2=17;l3=8; l4=3;l5=0;l6=24; break; // FRIDAY
    }
    drawLetter(l1,L1_POS); drawLetter(l2,L2_POS); drawLetter(l3,L3_POS);
    drawLetter(l4,L4_POS); drawLetter(l5,L5_POS); drawLetter(l6,L6_POS);
  } else {
    switch (dayOfWeek) {
      case 4: l1=19;l2=7; l3=20;l4=17;l5=18; break; // THURS
      case 6: l1=18;l2=0; l3=19;l4=20;l5=17; break; // SATUR
    }
    drawLetter(l1,L7_POS); drawLetter(l2,L8_POS); drawLetter(l3,L9_POS);
    drawLetter(l4,L10_POS); drawLetter(l5,L11_POS);
  }
}

void drawTemperature(int8_t temp) {
  display.getGraphicObject()->clear();
  drawLetter(19, 5);
  drawSpecial(5, 11);
  if (temp >= 10) {
    drawDigit(temp / 10, M1_POS);
    drawDigit(temp % 10, M2_POS);
  } else if (temp >= 0) {
    drawSpecial(1, M1_POS);
    drawDigit(temp, M2_POS);
  } else {
    drawSpecial(0, M1_POS);  // dash for negative
    drawDigit(-temp, M2_POS);
  }
  drawLetter(2, 33);
}

void drawCustomText(const char *text) {
  if (!text) return;
  display.getGraphicObject()->clear();
  uint16_t total_width = 0;
  for (const char *p = text; *p; p++) {
    if ((*p >= '0' && *p <= '9') || (*p >= 'A' && *p <= 'Z') || (*p >= 'a' && *p <= 'z')) {
      total_width += 7;
    } else if (*p == ':') {
      total_width += 4;
    } else if (*p == ' ') {
      total_width += 4;
    }
  }
  if (total_width > 0) total_width -= 1;
  uint8_t start_col = (total_width < TOTAL_COLS) ? (TOTAL_COLS - total_width) / 2 : 0;
  
  for (const char *p = text; *p && start_col < TOTAL_COLS; p++) {
    if (*p >= '0' && *p <= '9') {
      drawDigit(*p - '0', start_col); start_col += 7;
    } else if (*p >= 'A' && *p <= 'Z') {
      drawLetter(*p - 'A', start_col); start_col += 7;
    } else if (*p >= 'a' && *p <= 'z') {
      drawLetter(*p - 'a' + 26, start_col); start_col += 7;
    } else if (*p == ':') {
      drawColon(start_col + 1, true); start_col += 4;
    } else if (*p == ' ') {
      start_col += 4;
    }
  }
}

void drawLCDStaticText(const char *text) {
  if (!text) return;
  display.getGraphicObject()->clear();
  int textLength = strlen(text);
  int totalWidth = textLength * 7;
  int startCol   = (totalWidth < TOTAL_COLS) ? (TOTAL_COLS - totalWidth) / 2 : 0;
  if (startCol < 0) startCol = 0;
  
  for (int i = 0; i < textLength && startCol < TOTAL_COLS; i++) {
    char c = text[i];
    if (c >= '0' && c <= '9')      { drawDigit(c - '0', startCol);        startCol += 7; }
    else if (c >= 'A' && c <= 'Z') { drawLetter(c - 'A', startCol);       startCol += 7; }
    else if (c >= 'a' && c <= 'z') { drawLetter(c - 'a' + 26, startCol);  startCol += 7; }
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
  display.displayReset();
}

void drawLCDScrollingText(const char *text, uint8_t scrollPosition) {
  if (!text) return;
  int textLength = strlen(text);
  int startCol   = TOTAL_COLS - scrollPosition;

  for (int i = 0; i < textLength; i++) {
    char c = text[i];
    int charStartCol = startCol + (i * 7);
    if (charStartCol + 6 >= 0 && charStartCol < (int)TOTAL_COLS) {
      if (c >= '0' && c <= '9')      drawDigit(c - '0', charStartCol);
      else if (c >= 'A' && c <= 'Z') drawLetter(c - 'A', charStartCol);
      else if (c >= 'a' && c <= 'z') drawLetter(c - 'a' + 26, charStartCol);
      else if (c == ' ') {
        for (uint8_t row = 0; row < 8; row++)
          for (uint8_t col = 0; col < 7; col++)
            display.getGraphicObject()->setPoint(row, mapCol(charStartCol + col), false);
      } else {
        switch (c) {
          case ':':
            for (uint8_t row = 0; row < 8; row++)
              for (uint8_t col = 0; col < 4; col++)
                display.getGraphicObject()->setPoint(row, mapCol(charStartCol + col), false);
            drawColon(charStartCol + 1, true);
            break;
          case '-': drawSpecial(0, charStartCol); break;
          case '=': drawSpecial(5, charStartCol); break;
          default:
            for (uint8_t row = 0; row < 8; row++)
              for (uint8_t col = 0; col < 7; col++)
                display.getGraphicObject()->setPoint(row, mapCol(charStartCol + col), false);
            break;
        }
      }
    }
    if (i < textLength - 1) {
      int spaceCol = charStartCol + 6;
      if (spaceCol >= 0 && spaceCol < (int)TOTAL_COLS)
        display.getGraphicObject()->setColumn(mapCol(spaceCol), 0x00);
    }
  }
  // Clear leading blank area
  int textStartCol = TOTAL_COLS - (int)scrollPosition;
  for (int col = 0; col < textStartCol; col++) {
    if (col >= 0 && col < (int)TOTAL_COLS)
      display.getGraphicObject()->setColumn(mapCol(col), 0x00);
  }
  // Clear trailing blank area
  int textEndCol = textStartCol + (textLength * 7);
  for (int col = textEndCol; col < (int)TOTAL_COLS; col++) {
    if (col >= 0 && col < (int)TOTAL_COLS)
      display.getGraphicObject()->setColumn(mapCol(col), 0x00);
  }
}

// ========== EEPROM FUNCTIONS ==========
void saveAlarmToEEPROM() {
  EEPROM.write(EEPROM_ALARM_HOUR, alarmHour12);
  EEPROM.write(EEPROM_ALARM_MINUTE, alarmMinute);
  EEPROM.write(EEPROM_ALARM_AM, alarmAM ? 1 : 0);
  EEPROM.write(EEPROM_ALARM_ENABLED, alarmEnabled ? 1 : 0);
  EEPROM.write(EEPROM_MAGIC_NUMBER, MAGIC_NUM);
  EEPROM.put(EEPROM_ALARM_SKIP, alarmSkipDay);
  EEPROM.commit();
  beep(BEEP_BUTTON_FREQ, 50);
}

void loadAlarmFromEEPROM() {
  if (EEPROM.read(EEPROM_MAGIC_NUMBER) == MAGIC_NUM) {
    alarmHour12  = EEPROM.read(EEPROM_ALARM_HOUR);
    alarmMinute  = EEPROM.read(EEPROM_ALARM_MINUTE);
    alarmAM      = EEPROM.read(EEPROM_ALARM_AM) == 1;
    alarmEnabled = EEPROM.read(EEPROM_ALARM_ENABLED) == 1;
    EEPROM.get(EEPROM_ALARM_SKIP, alarmSkipDay);
    if (alarmHour12 < 1 || alarmHour12 > 12) alarmHour12 = 12;
    if (alarmMinute > 59) alarmMinute = 0;
  }
}

void saveExamToEEPROM() {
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

void loadExamFromEEPROM() {
  if (EEPROM.read(EEPROM_EXAM_MAGIC) == EXAM_MAGIC_NUM) {
    examStartHour = EEPROM.read(EEPROM_EXAM_START_H);
    examStartMin  = EEPROM.read(EEPROM_EXAM_START_M);
    examEndHour   = EEPROM.read(EEPROM_EXAM_END_H);
    examEndMin    = EEPROM.read(EEPROM_EXAM_END_M);
    examEnabled   = EEPROM.read(EEPROM_EXAM_ENABLED) == 1;
    examStarted   = EEPROM.read(EEPROM_EXAM_STARTED) == 1;
    if (examStartHour > 23) examStartHour = 0;
    if (examStartMin  > 59) examStartMin  = 0;
    if (examEndHour   > 23) examEndHour   = 0;
    if (examEndMin    > 59) examEndMin    = 0;
  }
}

void saveGlobalSettingsToEEPROM() {
  EEPROM.write(EEPROM_GLOBAL_BRIGHTNESS, currentGlobalBrightness);
  EEPROM.put(EEPROM_GLOBAL_SPEED, currentGlobalSpeed);
  EEPROM.commit();
}

void loadGlobalSettingsFromEEPROM() {
  currentGlobalBrightness = EEPROM.read(EEPROM_GLOBAL_BRIGHTNESS);
  if (currentGlobalBrightness > 15) currentGlobalBrightness = 3;
  EEPROM.get(EEPROM_GLOBAL_SPEED, currentGlobalSpeed);
  if (currentGlobalSpeed > 5000 || currentGlobalSpeed < 10) currentGlobalSpeed = 100;
}

void saveClockOffStatus() {
  EEPROM.put(EEPROM_CLOCK_OFF_UNTIL, clockOffUntil);
  EEPROM.commit();
}

void loadClockOffStatus() {
  EEPROM.get(EEPROM_CLOCK_OFF_UNTIL, clockOffUntil);
  if (clockOffUntil > 0 && clockOffUntil < (unsigned long)now.unixtime()) {
    clockOffUntil = 0;
    saveClockOffStatus();
  }
}

void saveHourFormatToEEPROM() {
  EEPROM.write(EEPROM_HOUR_FORMAT, use12HourFormat ? 1 : 0);
  EEPROM.commit();
}

void loadHourFormatFromEEPROM() {
  uint8_t savedFormat = EEPROM.read(EEPROM_HOUR_FORMAT);
  if (savedFormat == 0 || savedFormat == 1) {
    use12HourFormat = (savedFormat == 1);
  } else {
    bool switchState = digitalRead(HOUR_FORMAT_SWITCH_PIN);
    use12HourFormat  = !switchState;
    saveHourFormatToEEPROM();
  }
}

void savePasswordToEEPROM() {
  for (int i = 0; i <= MAX_PASSWORD_LENGTH; i++) {
    EEPROM.write(EEPROM_PASSWORD + i, storedPassword[i]);
    if (storedPassword[i] == '\0') break;
  }
  EEPROM.write(EEPROM_PASSWORD_MAGIC, PASSWORD_MAGIC);
  EEPROM.commit();
}

void loadPasswordFromEEPROM() {
  if (EEPROM.read(EEPROM_PASSWORD_MAGIC) == PASSWORD_MAGIC) {
    for (int i = 0; i < MAX_PASSWORD_LENGTH; i++) {
      storedPassword[i] = EEPROM.read(EEPROM_PASSWORD + i);
      if (storedPassword[i] == '\0') break;
    }
    storedPassword[MAX_PASSWORD_LENGTH] = '\0';
  } else {
    safeStringCopy(storedPassword, DEFAULT_PASSWORD, sizeof(storedPassword));
    savePasswordToEEPROM();
  }
}

void saveLastTextToEEPROM() {
  int addr = EEPROM_LAST_TEXT;
  for (int i = 0; i <= (int)strlen(lastSavedText) && i < 99; i++)
    EEPROM.write(addr + i, lastSavedText[i]);
  EEPROM.commit();
}

void loadLastTextFromEEPROM() {
  int  addr = EEPROM_LAST_TEXT;
  int  i    = 0;
  char c;
  do {
    c = EEPROM.read(addr + i);
    if (c != '\0' && (uint8_t)c != 0xFF && i < 99) { 
      lastSavedText[i] = c; 
      i++; 
    }
  } while (c != '\0' && (uint8_t)c != 0xFF && i < 99);
  lastSavedText[i] = '\0';
  if (strlen(lastSavedText) == 0) safeStringCopy(lastSavedText, "HELLO", sizeof(lastSavedText));
}

void saveStyleSpeedToEEPROM() {
  if (specificAnimationMode && specificAnimation <= 20) {
    EEPROM.put(EEPROM_STYLE_SPEEDS + (specificAnimation * 2), currentGlobalSpeed);
    EEPROM.commit();
  }
}

void saveTextStyleSpeedToEEPROM() {
  if (textEffectMode && currentTextStyle >= 1 && currentTextStyle <= 27) {
    EEPROM.put(EEPROM_TEXTSTYLE_SPEEDS + (currentTextStyle * 2), currentGlobalSpeed);
    EEPROM.commit();
  }
}

void loadAllSpeedsFromEEPROM() {
  for (int i = 0; i < 21; i++) {
    uint16_t s; EEPROM.get(EEPROM_STYLE_SPEEDS + (i * 2), s);
    if (s >= 10 && s <= 5000) defaultStyleSpeeds[i] = s;
  }
  for (int i = 1; i < 28; i++) {
    uint16_t s; EEPROM.get(EEPROM_TEXTSTYLE_SPEEDS + (i * 2), s);
    if (s >= 10 && s <= 2000) defaultTextStyleSpeeds[i] = s;
  }
}

// ========== UTILITY / BUZZER ==========
void beep(uint16_t freq, uint16_t dur) {
  if (!buzzerEnabled) return;
  tone(BUZZER_PIN, freq, dur);
  beepStartTime = millis();
  beepDuration  = dur;
  beepActive    = true;
  continuousBeep = false;
}

void beepBTCommand() { beep(BEEP_BT_COMMAND_FREQ, 100); }

void longBeep(uint16_t freq) {
  if (!buzzerEnabled) return;
  tone(BUZZER_PIN, freq);
  beepStartTime  = millis();
  beepActive     = true;
  continuousBeep = true;
  beepDuration   = 0;
}

void stopBuzzer() {
  noTone(BUZZER_PIN);
  beepActive     = false;
  continuousBeep = false;
}

void updateBuzzer() {
  if (beepActive && !continuousBeep && beepDuration > 0 &&
      millisDiff(millis(), beepStartTime) >= beepDuration)
    stopBuzzer();
}

bool isBeepSwitchOn() { return digitalRead(BEEP_SWITCH_PIN) == LOW; }

void readTemperature() {
  if (millisDiff(millis(), lastTempRead) >= TEMP_READ_INTERVAL) {
    lastTempRead = millis();
    temperature  = (int8_t)rtc.getTemperature();
  }
}

// ========== SPEED HELPERS ==========
uint16_t getEffectiveSpeed() {
  if (currentGlobalSpeed > 0 && currentGlobalSpeed <= 5000) return currentGlobalSpeed;
  if (textEffectMode && currentTextStyle >= 1 && currentTextStyle <= 27)
    return defaultTextStyleSpeeds[currentTextStyle];
  if (specificAnimationMode && specificAnimation <= 20)
    return defaultStyleSpeeds[specificAnimation];
  if (daftPunkMode) return defaultStyleSpeeds[1];
  return defaultStyleSpeeds[0];
}

void resetMatrix() {
  display.displayClear();
  display.getGraphicObject()->clear();
  display.displayReset();
}

// ========== DISPLAY: CLOCK ==========
void updateDisplayedClockTime() {
  uint8_t hour12 = now.hour() % 12;
  if (hour12 == 0) hour12 = 12;
  uint8_t hour24 = now.hour();
  uint8_t minute = now.minute();
  uint8_t second = now.second();
  uint8_t dispHour = use12HourFormat ? hour12 : hour24;

  if (initialDraw) {
    drawCustomTime(dispHour, minute, second, colonState);
    displayedHour12  = dispHour;
    displayedMinute  = minute;
    displayedSecond  = second;
    initialDraw      = false;
    return;
  }
  drawColon(C1_POS, colonState);
  drawColon(C2_POS, colonState);

  if (second != displayedSecond) {
    drawDigit(second % 10, S2_POS);
    if (second / 10 != displayedSecond / 10) drawDigit(second / 10, S1_POS);
    displayedSecond = second;
  }
  if (minute != displayedMinute) {
    drawDigit(minute % 10, M2_POS);
    if (minute / 10 != displayedMinute / 10) drawDigit(minute / 10, M1_POS);
    displayedMinute = minute;
  }
  if (dispHour != displayedHour12) {
    drawDigit(dispHour % 10, H2_POS);
    if (dispHour / 10 != displayedHour12 / 10) drawDigit(dispHour / 10, H1_POS);
    displayedHour12 = dispHour;
  }
}

void updateDisplayedStopwatchTime(uint8_t hours, uint8_t minutes, uint8_t seconds) {
  if (stopwatchInitialDraw) {
    drawCustomTime(hours, minutes, seconds, colonState);
    displayedStopwatchHours   = hours;
    displayedStopwatchMinutes = minutes;
    displayedStopwatchSeconds = seconds;
    stopwatchInitialDraw      = false;
    return;
  }
  drawColon(C1_POS, colonState);
  drawColon(C2_POS, colonState);
  if (seconds != displayedStopwatchSeconds) {
    drawDigit(seconds % 10, S2_POS);
    if (seconds / 10 != displayedStopwatchSeconds / 10) drawDigit(seconds / 10, S1_POS);
    displayedStopwatchSeconds = seconds;
  }
  if (minutes != displayedStopwatchMinutes) {
    drawDigit(minutes % 10, M2_POS);
    if (minutes / 10 != displayedStopwatchMinutes / 10) drawDigit(minutes / 10, M1_POS);
    displayedStopwatchMinutes = minutes;
  }
  if (hours != displayedStopwatchHours) {
    drawDigit(hours % 10, H2_POS);
    if (hours / 10 != displayedStopwatchHours / 10) drawDigit(hours / 10, H1_POS);
    displayedStopwatchHours = hours;
  }
}

void updateInfoModeDisplay() {
  if (infoModeNeedsUpdate) {
    infoModeNeedsUpdate = false;
    display.getGraphicObject()->clear();
    uint8_t h = now.hour();
    switch (infoDisplayState) {
      case 0: drawDate(now.day(), now.month(), now.year()); break;
      case 1: {
        uint8_t hr12 = now.hour() % 12;
        if (hr12 == 0) hr12 = 12;
        drawTimeWithAMPM(hr12, now.minute(), (now.hour() >= 12), colonState);
        break;
      }
      case 2: drawDay(now.dayOfTheWeek()); break;
      case 3: {
        int8_t dispTemp = temperature;
        if      (h >= 9  && h < 12) dispTemp += 2;
        else if (h >= 12 && h < 17) dispTemp += 3;
        else if (h >= 17 && h < 21) dispTemp -= 2;
        else if (h >= 21)           dispTemp -= 3;
        else if (h < 5)             dispTemp -= 5;
        if (dispTemp < -40) dispTemp = -40;
        if (dispTemp >  80) dispTemp =  80;
        drawTemperature(dispTemp);
        break;
      }
    }
  }
  if (millisDiff(millis(), infoModeStartTime) >= DISPLAY_CYCLE_INTERVAL) {
    infoModeStartTime   = millis();
    infoDisplayState    = (infoDisplayState + 1) % 4;
    infoModeNeedsUpdate = true;
  }
}

void updateTimeOverDisplay() {
  display.displayClear();
  display.setTextAlignment(PA_CENTER);
  snprintf(displayBuffer, sizeof(displayBuffer), colonState ? "TIME UP" : " ");
  display.print(displayBuffer);
}

void updateTextDisplay() {
  if (displayNeedsUpdate || initialDraw) {
    display.displayClear();
    display.getGraphicObject()->clear();
  }
  display.setTextAlignment(PA_CENTER);
  switch (mode) {
    case 1:  snprintf(displayBuffer, 12, alarmEnabled ? "Alarm-ON" : " Alarm ");  display.print(displayBuffer); break;
    case 2:  snprintf(displayBuffer, 12, "Timer");    display.print(displayBuffer); break;
    case 3:  snprintf(displayBuffer, 12, "Hour: %02d", alarmHour12);   display.print(displayBuffer); break;
    case 4:  snprintf(displayBuffer, 12, "Min: %02d",  alarmMinute);   display.print(displayBuffer); break;
    case 5:  snprintf(displayBuffer, 12, "%s", alarmAM ? "AM" : "PM"); display.print(displayBuffer); break;
    case 6:  snprintf(displayBuffer, 12, "Hour: %02d", stopwatchHours);   display.print(displayBuffer); break;
    case 7:  snprintf(displayBuffer, 12, "Min: %02d",  stopwatchMinutes); display.print(displayBuffer); break;
    case 8:  if (!stopwatchRunning) { snprintf(displayBuffer, 12, "Sec: %02d", stopwatchSeconds); display.print(displayBuffer); } break;
    case 13: snprintf(displayBuffer, 12, examEnabled ? "Exam-ON" : " Exam ");  display.print(displayBuffer); break;
    case 14: snprintf(displayBuffer, 14, "Srt-H: %02d", examStartHour); display.print(displayBuffer); break;
    case 15: snprintf(displayBuffer, 14, "Srt-M: %02d", examStartMin);  display.print(displayBuffer); break;
    case 16: snprintf(displayBuffer, 14, "End-H: %02d", examEndHour);   display.print(displayBuffer); break;
    case 17: snprintf(displayBuffer, 14, "End-M: %02d", examEndMin);    display.print(displayBuffer); break;
    case 18: snprintf(displayBuffer, 12, "Info Mode"); display.print(displayBuffer); break;
    default: break;
  }
  displayNeedsUpdate = false;
  initialDraw        = false;
}

void clearDisplayCompletely() {
  display.displayClear();
  display.getGraphicObject()->clear();
  display.displayReset();
}

// ========== PRECISE TIME UPDATE ==========
void updateTimeWithPreciseBeep() {
  static uint8_t  lastRTCSecond      = 255;
  static uint8_t  lastBrightnessHour = 255;
  static bool     lastSwitchState    = HIGH;
  static bool     lastStableState    = HIGH;
  static unsigned long lastDebounceTime = 0;
  static unsigned long lastSaveTime     = 0;
  static bool     formatChanged = false;

  now = rtc.now();
  uint8_t currentSecond = now.second();
  uint8_t currentHour_  = now.hour();

  bool currentSwitchState = digitalRead(HOUR_FORMAT_SWITCH_PIN);
  if (currentSwitchState != lastStableState) lastDebounceTime = millis();
  if (millisDiff(millis(), lastDebounceTime) > 50) {
    if (currentSwitchState != lastSwitchState) {
      lastSwitchState  = currentSwitchState;
      use12HourFormat  = !currentSwitchState;
      initialDraw      = true;
      displayNeedsUpdate = true;
      formatChanged    = true;
      lastSaveTime     = millis();
      beep(BEEP_BUTTON_FREQ, 100);
    }
  }
  lastStableState = currentSwitchState;

  if (formatChanged && millisDiff(millis(), lastSaveTime) > 2000) {
    saveHourFormatToEEPROM();
    formatChanged = false;
  }

  if (currentSecond != lastRTCSecond) {
    lastRTCSecond = currentSecond;
    colonState    = !colonState;

    if (mode == 0 && !examEnabled && !styleModeActive && !clockOff &&
        isBeepSwitchOn() && currentSecond != lastSecondBeeped) {
      lastSecondBeeped = currentSecond;
      beep((currentHour_ >= 21 || currentHour_ < 6) ? BEEP_NIGHT_FREQ : BEEP_SECOND_FREQ,
           (currentHour_ >= 21 || currentHour_ < 6) ? 30 : 60);
    }
    readTemperature();
  }

  if (currentHour_ != lastBrightnessHour) {
    lastBrightnessHour = currentHour_;
    display.setIntensity((currentHour_ >= 6 && currentHour_ < 21)
                         ? currentGlobalBrightness : NIGHT_BRIGHTNESS);
  }
}

// ========== CLOCK OFF TIMEOUT ==========
void checkClockOffTimeout() {
  if (clockOff && clockOffUntil > 0) {
    if ((unsigned long)now.unixtime() >= clockOffUntil) {
      clockOff      = false;
      clockOffUntil = 0;
      saveClockOffStatus();
      resetToClockMode();
      beepBTCommand();
    }
  }
}

// ========== RESET TO CLOCK ==========
void resetToClockMode() {
  if (clockOff) return;
  mode               = 0;
  initialDraw        = true;
  displayNeedsUpdate = true;
  stopwatchInitialDraw = true;
  styleModeActive    = false;
  textEffectMode     = false;
  specificAnimationMode = false;
  daftPunkMode       = false;
  clockMode          = false;
  lcdStaticMode      = false;
  rptModeActive      = false;
  sequenceIndex      = 0;
  display.displayClear();
  display.displayReset();
  display.setSpeed(0);
  display.setPause(0);
  display.setTextAlignment(PA_CENTER);
  display.getGraphicObject()->clear();
  safeStringCopy(curMessage, "Welcome", sizeof(curMessage));
  textStyle   = 1;
  effectSpeed = 50;
  stopBuzzer();
  alertDisplayed  = false;
  examAlertActive = false;
  stopwatchRunning = false;
  stopwatchOver    = false;
  alarmRinging     = false;
}

void forceResetToClock() {
  mode               = 0;
  rptModeActive      = false;
  sequenceIndex      = 0;
  styleModeActive    = false;
  textEffectMode     = false;
  specificAnimationMode = false;
  daftPunkMode       = false;
  clockMode          = false;
  lcdStaticMode      = false;
  initialDraw        = true;
  displayNeedsUpdate = true;
  stopwatchInitialDraw = true;
  display.displayClear();
  display.getGraphicObject()->clear();
  display.displayReset();
  display.setTextAlignment(PA_CENTER);
  display.setSpeed(0);
  display.setPause(0);
  beep(BEEP_BUTTON_FREQ, 100); delay(100); beep(BEEP_BUTTON_FREQ, 100);
}

// ========== PASSWORD FUNCTIONS ==========
bool checkPassword() { return passwordEntered; }

void askForPassword() {
  if (!passwordAsked && !passwordEntered) {
    passwordAsked = true;
    SerialBT.println("\n🔒 ENTER YOUR PASSWORD:");
    SerialBT.println("Type your password and press Enter");
  }
}

void processPassword(const String &input) {
  if (passwordEntered) return;
  if (passwordAttempts >= MAX_PASSWORD_ATTEMPTS) {
    if (millisDiff(millis(), lastPasswordAttempt) < PASSWORD_COOLDOWN) {
      unsigned long rem = (PASSWORD_COOLDOWN - millisDiff(millis(), lastPasswordAttempt)) / 1000;
      SerialBT.print("⏰ Please wait "); SerialBT.print(rem); SerialBT.println("s.");
      return;
    }
    passwordAttempts = 0;
  }
  if (input == storedPassword) {
    passwordEntered  = true;
    passwordAsked    = false;
    passwordAttempts = 0;
    SerialBT.println("\n✅ WELCOME SIR! 👋😊");
    SerialBT.println("📋 Type 'help' to see available commands.");
    SerialBT.println("🔐 Type 'passwordchange' to change your password.");
    beepBTCommand(); delay(100); beepBTCommand();
  } else {
    passwordAttempts++;
    lastPasswordAttempt = millis();
    SerialBT.println("\n❌ WRONG PASSWORD.");
    SerialBT.print("🔒 Attempts: "); SerialBT.print(passwordAttempts);
    SerialBT.print("/"); SerialBT.println(MAX_PASSWORD_ATTEMPTS);
    if (passwordAttempts >= MAX_PASSWORD_ATTEMPTS)
      SerialBT.println("⏰ Please wait 30 seconds before trying again.");
  }
}

void startPasswordChangeProcess() {
  passwordChangeState = PASSWORD_CHANGE_VERIFYING;
  SerialBT.println("\n🔐 PASSWORD CHANGE REQUESTED");
  SerialBT.println("Please enter your CURRENT password to verify:");
}

void processPasswordChange(const String &input) {
  switch (passwordChangeState) {
    case PASSWORD_CHANGE_VERIFYING:
      if (input == storedPassword) {
        passwordAttempts    = 0;
        passwordChangeState = PASSWORD_CHANGE_NEW_PASSWORD;
        SerialBT.println("✅ Verified! Enter NEW password (4-20 chars):");
      } else {
        passwordAttempts++;
        if (passwordAttempts >= MAX_PASSWORD_ATTEMPTS) {
          SerialBT.println("❌ Too many failed attempts. Cancelled.");
          passwordChangeState = PASSWORD_CHANGE_NONE;
        } else {
          SerialBT.println("❌ Wrong password, try again:");
        }
      }
      break;
    case PASSWORD_CHANGE_NEW_PASSWORD:
      if (input.length() >= 4 && input.length() <= MAX_PASSWORD_LENGTH) {
        safeStringCopy(tempNewPassword, input.c_str(), sizeof(tempNewPassword));
        passwordChangeState = PASSWORD_CHANGE_CONFIRM;
        SerialBT.println("🔐 Confirm new password:");
      } else {
        SerialBT.println("❌ Invalid length (4-20 chars). Try again:");
      }
      break;
    case PASSWORD_CHANGE_CONFIRM:
      if (input == tempNewPassword) {
        safeStringCopy(storedPassword, tempNewPassword, sizeof(storedPassword));
        savePasswordToEEPROM();
        SerialBT.println("✅ PASSWORD CHANGED!");
        beepBTCommand(); delay(200); beepBTCommand(); delay(200); beepBTCommand();
        passwordChangeState = PASSWORD_CHANGE_NONE;
      } else {
        SerialBT.println("❌ Passwords do not match. Cancelled.");
        passwordChangeState = PASSWORD_CHANGE_NONE;
      }
      break;
    default:
      passwordChangeState = PASSWORD_CHANGE_NONE;
      break;
  }
}

// ========== DIGIT BUFFER (IR numeric input) ==========
void showDigitBuffer() {
  if (bufferIndex == 0) return;
  char tempBuffer[3]; 
  strncpy(tempBuffer, digitBuffer, bufferIndex); 
  tempBuffer[bufferIndex] = '\0';
  int  currentValue = atoi(tempBuffer);
  char displayText[20] = "";
  switch (mode) {
    case 3:  snprintf(displayText, sizeof(displayText), "Hour:%02d",    currentValue); break;
    case 4:  snprintf(displayText, sizeof(displayText), "Min:%02d",     currentValue); break;
    case 6:  snprintf(displayText, sizeof(displayText), "Hour:%02d",    currentValue); break;
    case 7:  snprintf(displayText, sizeof(displayText), "Min:%02d",     currentValue); break;
    case 8:  snprintf(displayText, sizeof(displayText), "Sec:%02d",     currentValue); break;
    case 14: snprintf(displayText, sizeof(displayText), "SrtH:%02d",    currentValue); break;
    case 15: snprintf(displayText, sizeof(displayText), "SrtM:%02d",    currentValue); break;
    case 16: snprintf(displayText, sizeof(displayText), "EndH:%02d",    currentValue); break;
    case 17: snprintf(displayText, sizeof(displayText), "EndM:%02d",    currentValue); break;
    default: return;
  }
  display.displayClear();
  display.getGraphicObject()->clear();
  display.setTextAlignment(PA_CENTER);
  display.print(displayText);
  display.displayAnimate();
}

void processDigitBuffer() {
  if (bufferIndex == 0) return;
  int   value       = atoi(digitBuffer);
  bool  validInput  = false;
  bool  resetToZero = false;

  switch (mode) {
    case 3:
      if (value >= 1 && value <= 12) { alarmHour12 = value;       validInput = true; }
      else                           { alarmHour12 = 12;           resetToZero = true; }
      break;
    case 4:
      if (value >= 0 && value <= 59) { alarmMinute = value;        validInput = true; }
      else                           { alarmMinute = 0;            resetToZero = true; }
      break;
    case 6:
      if (value >= 0 && value <= 23) { stopwatchHours = value;     validInput = true; }
      else                           { stopwatchHours = 0;         resetToZero = true; }
      break;
    case 7:
      if (value >= 0 && value <= 59) { stopwatchMinutes = value;   validInput = true; }
      else                           { stopwatchMinutes = 0;       resetToZero = true; }
      break;
    case 8:
      if (value >= 0 && value <= 59) { stopwatchSeconds = value;   validInput = true; }
      else                           { stopwatchSeconds = 0;       resetToZero = true; }
      break;
    case 14:
      if (value >= 0 && value <= 23) { examStartHour = value;      validInput = true; }
      else                           { examStartHour = 0;          resetToZero = true; }
      break;
    case 15:
      if (value >= 0 && value <= 59) { examStartMin = value;       validInput = true; }
      else                           { examStartMin = 0;           resetToZero = true; }
      break;
    case 16:
      if (value >= 0 && value <= 23) { examEndHour = value;        validInput = true; }
      else                           { examEndHour = 0;            resetToZero = true; }
      break;
    case 17:
      if (value >= 0 && value <= 59) { examEndMin = value;         validInput = true; }
      else                           { examEndMin = 0;             resetToZero = true; }
      break;
  }

  bufferIndex = 0; 
  digitBuffer[0] = 0; 
  digitBuffer[1] = 0;
  displayNeedsUpdate = true;
  updateTextDisplay();
  display.displayAnimate();

  if (validInput) {
    beep(BEEP_BUTTON_FREQ, 150);
  } else if (resetToZero) {
    beep(2700, 300);
    errorDisplayStart  = millis();
    errorDisplayActive = true;
  }
}

// ========== IR REMOTE ==========
void setupIRRemote() {
  IrReceiver.begin(IR_RECEIVER_PIN, ENABLE_LED_FEEDBACK);
}

void handleIRCommand(uint8_t command) {
  switch (command) {
    case IR_POWER_CMD:    handleIRPowerButton();  break;
    case IR_MODE_CMD:     modeSelectAction();      break;
    case IR_MUTE_CMD:     handleIRMuteButton();   break;
    case IR_HOLD_CMD:     setConfirmAction();      break;
    case IR_PREV_CMD:     handleIRPrevButton();    break;
    case IR_NEXT_CMD:     handleIRNextButton();    break;
    case IR_EQ_CMD:       handleIREQButton();      break;
    case IR_VOL_MINUS_CMD: handleIRVolMinus();     break;
    case IR_VOL_PLUS_CMD:  handleIRVolPlus();      break;
    case IR_RPT_CMD:      handleIRRPTButton();     break;
    case IR_USD_CMD:      handleIRUSDButton();     break;
    case IR_0_CMD:        handleIRDigit(0);        break;
    case IR_1_CMD:        handleIRDigit(1);        break;
    case IR_2_CMD:        handleIRDigit(2);        break;
    case IR_3_CMD:        handleIRDigit(3);        break;
    case IR_4_CMD:        handleIRDigit(4);        break;
    case IR_5_CMD:        handleIRDigit(5);        break;
    case IR_6_CMD:        handleIRDigit(6);        break;
    case IR_7_CMD:        handleIRDigit(7);        break;
    case IR_8_CMD:        handleIRDigit(8);        break;
    case IR_9_CMD:        handleIRDigit(9);        break;
    default: break;
  }
}

void handleIRRemote() {
  if (IrReceiver.decode()) {
    unsigned long now_ = millis();
    if (millisDiff(now_, lastIRTime) > IR_DEBOUNCE) {
      lastIRTime = now_;
      if (IrReceiver.decodedIRData.address == NEC_ADDRESS)
        handleIRCommand(IrReceiver.decodedIRData.command);
    }
    IrReceiver.resume();
  }
}

void handleIRPowerButton() {
  powerCycleState = (powerCycleState + 1) % 3;
  beep(BEEP_BUTTON_FREQ, 100);
  switch (powerCycleState) {
    case 0:
      clockOff = false; clockOffUntil = 0;
      use12HourFormat = true; saveHourFormatToEEPROM();
      saveClockOffStatus(); resetToClockMode();
      break;
    case 1:
      use12HourFormat = false; saveHourFormatToEEPROM();
      initialDraw = true; displayNeedsUpdate = true;
      break;
    case 2:
      clockOff = true; clockOffUntil = 0;
      saveClockOffStatus(); clearDisplayCompletely();
      break;
  }
}

void handleIRMuteButton() {
  buzzerIRState = !buzzerIRState;
  buzzerEnabled = buzzerIRState;
  beep(BEEP_BUTTON_FREQ, 100);
  if (!buzzerIRState) stopBuzzer();
}

void handleIRPrevButton() {
  if (styleModeActive) {
    if (textEffectMode) {
      currentGlobalSpeed = min((uint16_t)2000, (uint16_t)(currentGlobalSpeed + 10));
      saveTextStyleSpeedToEEPROM();
    } else if (specificAnimationMode || daftPunkMode) {
      currentGlobalSpeed = min((uint16_t)5000, (uint16_t)(currentGlobalSpeed + 10));
      saveStyleSpeedToEEPROM();
    } else {
      currentGlobalSpeed = min((uint16_t)2000, (uint16_t)(currentGlobalSpeed + 10));
    }
    speedChanged = true; lastSpeedChange = millis();
    beep(BEEP_BUTTON_FREQ, 100);
  } else if ((mode >= 3 && mode <= 8) || (mode >= 14 && mode <= 17)) {
    decrementValue(); beep(BEEP_BUTTON_FREQ, 100);
  }
}

void handleIRNextButton() {
  if (styleModeActive) {
    if (textEffectMode) {
      currentGlobalSpeed = (currentGlobalSpeed > 15) ? currentGlobalSpeed - 10 : 10;
      saveTextStyleSpeedToEEPROM();
    } else if (specificAnimationMode || daftPunkMode) {
      currentGlobalSpeed = (currentGlobalSpeed > 110) ? currentGlobalSpeed - 10 : 10;
      saveStyleSpeedToEEPROM();
    } else {
      currentGlobalSpeed = (currentGlobalSpeed > 15) ? currentGlobalSpeed - 10 : 10;
    }
    speedChanged = true; lastSpeedChange = millis();
    beep(BEEP_BUTTON_FREQ, 100);
  } else if ((mode >= 3 && mode <= 8) || (mode >= 14 && mode <= 17)) {
    incrementValue(); beep(BEEP_BUTTON_FREQ, 100);
  }
}

void handleIREQButton() {
  styleModeActive = textEffectMode = specificAnimationMode = daftPunkMode = clockMode = false;
  mode = 18;
  infoModeStartTime   = millis();
  infoDisplayState    = 0;
  infoModeNeedsUpdate = true;
  initialDraw         = true;
  displayNeedsUpdate  = true;
  display.displayClear(); display.getGraphicObject()->clear();
  beep(2700, 100);
}

void handleIRVolMinus() {
  if (currentGlobalBrightness > 0) {
    currentGlobalBrightness--;
    display.setIntensity(currentGlobalBrightness);
    saveGlobalSettingsToEEPROM();
    if (styleModeActive) initialDraw = true;
    beep(2700, 50);
  }
}

void handleIRVolPlus() {
  if (currentGlobalBrightness < 15) {
    currentGlobalBrightness++;
    display.setIntensity(currentGlobalBrightness);
    saveGlobalSettingsToEEPROM();
    if (styleModeActive) initialDraw = true;
    beep(2700, 50);
  }
}

void handleIRRPTButton() {
  beep(BEEP_BUTTON_FREQ, 50);
  if (!rptModeActive) {
    rptModeActive = true; sequenceIndex = 0;
  } else {
    sequenceIndex++;
    if (sequenceIndex >= sizeof(textStyleSequence) / sizeof(textStyleSequence[0]))
      sequenceIndex = 0;
  }
  activateRPTTextStyle();
}

void handleIRUSDButton() {
  beep(BEEP_BUTTON_FREQ, 100); delay(100); beep(BEEP_BUTTON_FREQ, 100);
  if (rptModeActive) {
    rptModeActive = false; sequenceIndex = 0;
    styleModeActive = textEffectMode = specificAnimationMode = false;
    daftPunkMode = clockMode = lcdStaticMode = false;
    mode = 0; initialDraw = true; displayNeedsUpdate = true;
    display.displayClear(); display.getGraphicObject()->clear(); display.displayReset();
    updateTimeWithPreciseBeep(); updateDisplayedClockTime();
  } else {
    discardAction();
  }
}

void handleIRDigit(uint8_t digit) {
  bool inSettingMode = (mode >= 3 && mode <= 8) || (mode >= 14 && mode <= 17);

  if (inSettingMode) {
    if (millisDiff(millis(), lastDigitTime) > DIGIT_TIMEOUT) {
      bufferIndex = 0; digitBuffer[0] = 0; digitBuffer[1] = 0;
    }
    lastDigitTime = millis();
    if (bufferIndex < 2) {
      digitBuffer[bufferIndex++] = '0' + digit;
      beep(BEEP_BUTTON_FREQ, 30);
      showDigitBuffer();
    }
    if (bufferIndex == 2) {
      delay(50);
      processDigitBuffer();
    }
  } else {
    if (styleModeActive) resetMatrix();
    switch (digit) {
      case 0: activateAnimation(10, "Sinewave");       break;
      case 1: activateAnimation(11, "Wiper");           break;
      case 2: activateAnimation(2,  "Spectrum 1");      break;
      case 3: activateAnimation(3,  "Spectrum 2");      break;
      case 4: activateAnimation(4,  "Hearts");          break;
      case 5: activateAnimation(13, "Pacman");          break;
      case 6: activateAnimation(18, "Space Invader");   break;
      case 7: activateAnimation(20, "Eyes");            break;
      case 8: activateAnimation(8,  "Midline 2");       break;
      case 9: activateAnimation(9,  "Heartbeat");       break;
    }
  }
}

void activateAnimation(uint8_t styleNumber, const char *animationName) {
  daftPunkMode = false; specificAnimationMode = true;
  textEffectMode = false; clockMode = false;
  styleModeActive = true;
  specificAnimation = styleNumber;
  restartAnim = true;
  currentGlobalSpeed = 0;
  resetMatrix();
  beep(BEEP_BUTTON_FREQ, 100);
  Serial.print(animationName); Serial.print(" activated. Speed: ");
  Serial.println(defaultStyleSpeeds[styleNumber]);
}

// ========== RPT ==========
void activateRPTTextStyle() {
  if (!rptModeActive) return;
  uint8_t currentStyle = textStyleSequence[sequenceIndex];
  daftPunkMode = false; specificAnimationMode = false;
  textEffectMode = true; clockMode = false;
  styleModeActive = true;
  currentTextStyle = currentStyle;
  lcdStaticMode    = (currentTextStyle == 26);
  safeStringCopy(newMessage, lastSavedText, sizeof(newMessage));
  if (currentTextStyle == 27) {
    int len = strlen(newMessage);
    if (len > 0 && newMessage[len-1] != '+' && len < (int)sizeof(newMessage) - 1) {
      newMessage[len] = '+'; newMessage[len+1] = '\0';
    }
  }
  newMessageAvailable = true;
  display.displayClear(); display.getGraphicObject()->clear(); display.displayReset();
}

void handleRPTDiscard() {
  rptModeActive = false; sequenceIndex = 0;
  styleModeActive = textEffectMode = specificAnimationMode = false;
  daftPunkMode = clockMode = lcdStaticMode = false;
  mode = 0; initialDraw = true; displayNeedsUpdate = true;
  display.displayClear(); display.getGraphicObject()->clear(); display.displayReset();
}

// ========== BUTTON ACTIONS ==========
void incrementValue() {
  beep(BEEP_BUTTON_FREQ, 30);
  displayNeedsUpdate = true;
  switch (mode) {
    case 3:  alarmHour12      = (alarmHour12 % 12) + 1;              break;
    case 4:  alarmMinute      = (alarmMinute + 1) % 60;              break;
    case 5:  alarmAM          = !alarmAM;                             break;
    case 6:  stopwatchHours   = (stopwatchHours + 1) % 24;           break;
    case 7:  stopwatchMinutes = (stopwatchMinutes + 1) % 60;         break;
    case 8:  if (!stopwatchRunning) stopwatchSeconds = (stopwatchSeconds + 1) % 60; break;
    case 14: examStartHour    = (examStartHour + 1) % 24;            break;
    case 15: examStartMin     = (examStartMin + 1) % 60;             break;
    case 16: examEndHour      = (examEndHour + 1) % 24;              break;
    case 17: examEndMin       = (examEndMin + 1) % 60;               break;
  }
}

void decrementValue() {
  beep(BEEP_BUTTON_FREQ, 30);
  displayNeedsUpdate = true;
  switch (mode) {
    case 3:  alarmHour12      = (alarmHour12 == 1)  ? 12 : alarmHour12 - 1;      break;
    case 4:  alarmMinute      = (alarmMinute == 0)  ? 59 : alarmMinute - 1;      break;
    case 5:  alarmAM          = !alarmAM;                                          break;
    case 6:  stopwatchHours   = (stopwatchHours == 0)   ? 23 : stopwatchHours - 1;   break;
    case 7:  stopwatchMinutes = (stopwatchMinutes == 0) ? 59 : stopwatchMinutes - 1; break;
    case 8:  if (!stopwatchRunning) stopwatchSeconds = (stopwatchSeconds == 0) ? 59 : stopwatchSeconds - 1; break;
    case 14: examStartHour    = (examStartHour == 0)  ? 23 : examStartHour - 1;  break;
    case 15: examStartMin     = (examStartMin == 0)   ? 59 : examStartMin - 1;   break;
    case 16: examEndHour      = (examEndHour == 0)    ? 23 : examEndHour - 1;    break;
    case 17: examEndMin       = (examEndMin == 0)     ? 59 : examEndMin - 1;     break;
  }
}

void handleButton(uint8_t pin, void (*action)()) {
  static unsigned long lastPress[5] = {0};
  uint8_t idx = 0;
  if      (pin == MODE_SELECT_PIN) idx = 0;
  else if (pin == SET_CONFIRM_PIN) idx = 1;
  else if (pin == INCREASE_PIN)   idx = 2;
  else if (pin == DECREASE_PIN)   idx = 3;
  else if (pin == DISCARD_PIN)    idx = 4;
  if (!digitalRead(pin)) {
    if (millisDiff(millis(), lastPress[idx]) > 200) {
      lastPress[idx] = millis();
      action();
    }
    while (!digitalRead(pin)) delay(10);
  }
}

void modeSelectAction() {
  if (clockOff)    { beep(800, 100); return; }
  if (examEnabled) { beep(800, 100); return; }
  if (mode == 10 || mode == 11) {
    stopBuzzer(); alarmRinging = false;
    mode = 0; initialDraw = true; displayNeedsUpdate = true;
    beep(BEEP_BUTTON_FREQ, 100); return;
  }
  if (styleModeActive) { resetToClockMode(); beep(800, 100); return; }
  if      (mode == 0)  mode = 1;
  else if (mode == 1)  mode = 2;
  else if (mode == 2)  mode = 13;
  else if (mode == 13) mode = 18;
  else if (mode == 18) mode = 0;
  else                 mode = 0;
  if (mode == 18) {
    infoModeStartTime = millis(); infoDisplayState = 0;
    infoModeNeedsUpdate = true; initialDraw = true;
  }
  initialDraw = true; displayNeedsUpdate = true;
  beep(BEEP_BUTTON_FREQ, 100);
}

void setConfirmAction() {
  beep(BEEP_BUTTON_FREQ, 250);
  displayNeedsUpdate = true;
  switch (mode) {
    case 1:  mode = 3;  initialDraw = true; break;
    case 2:  mode = 6;  stopwatchHours = stopwatchMinutes = stopwatchSeconds = 0; initialDraw = true; break;
    case 3:  mode = 4;  initialDraw = true; break;
    case 4:  mode = 5;  initialDraw = true; break;
    case 5:  alarmEnabled = true; saveAlarmToEEPROM(); mode = 0; initialDraw = true; break;
    case 6:  mode = 7;  initialDraw = true; break;
    case 7:  mode = 8;  initialDraw = true; break;
    case 8:
      stopwatchTotalTime = ((uint32_t)stopwatchHours * 3600000UL) +
                           ((uint32_t)stopwatchMinutes * 60000UL) +
                           ((uint32_t)stopwatchSeconds * 1000UL);
      if (stopwatchTotalTime > 0) {
        stopwatchStartTime = millis(); stopwatchRunning = true;
        stopwatchInitialDraw = true; mode = 9;
      }
      break;
    case 9:
      if (stopwatchRunning) {
        unsigned long elapsed = millisDiff(millis(), stopwatchStartTime);
        if (elapsed < stopwatchTotalTime) stopwatchTotalTime -= elapsed;
        stopwatchRunning = false; mode = 2; initialDraw = true;
      }
      break;
    case 13: mode = 14; initialDraw = true; break;
    case 14: mode = 15; initialDraw = true; break;
    case 15: mode = 16; initialDraw = true; break;
    case 16: mode = 17; initialDraw = true; break;
    case 17: examEnabled = true; examStarted = false; saveExamToEEPROM(); mode = 0; initialDraw = true; break;
    case 18: infoModeStartTime = millis(); infoDisplayState = 0; infoModeNeedsUpdate = true; initialDraw = true; break;
  }
}

void discardAction() {
  beep(BEEP_BUTTON_FREQ, 100); delay(100); beep(BEEP_BUTTON_FREQ, 100);
  displayNeedsUpdate = true;
  if (rptModeActive) { handleRPTDiscard(); return; }
  if      (mode == 10) { stopBuzzer(); alarmRinging = false; alarmEnabled = false; saveAlarmToEEPROM(); mode = 0; initialDraw = true; }
  else if (mode == 11) { stopBuzzer(); stopwatchOver = false; mode = 0; initialDraw = true; }
  else if (examEnabled) { stopBuzzer(); examEnabled = examStarted = false; examAlertActive = false; saveExamToEEPROM(); mode = 0; initialDraw = true; }
  else if (mode == 9 && stopwatchRunning) { stopwatchRunning = false; stopBuzzer(); resetToClockMode(); }
  else if (mode >= 3 && mode <= 8)  { mode = 0; alarmEnabled = false; saveAlarmToEEPROM(); initialDraw = true; }
  else if (mode >= 14 && mode <= 17){ mode = 0; examEnabled = false; saveExamToEEPROM(); initialDraw = true; }
  else if (mode == 1 || mode == 2 || mode == 13 || mode == 18) { mode = 0; initialDraw = true; }
  else if (mode == 0) {
    if (alarmEnabled) { alarmEnabled = false; saveAlarmToEEPROM(); }
    stopwatchRunning = false; stopwatchOver = false; stopBuzzer(); initialDraw = true;
  }
}

void handleButtons() {
  handleButton(MODE_SELECT_PIN, modeSelectAction);
  handleButton(SET_CONFIRM_PIN, setConfirmAction);
  handleButton(DISCARD_PIN,     discardAction);

  static unsigned long increaseStart = 0, decreaseStart = 0;
  static bool          increaseLong  = false, decreaseLong = false;
  static unsigned long lastAutoInc   = 0, lastAutoDec = 0;

  if (!digitalRead(INCREASE_PIN)) {
    if (!increaseStart) increaseStart = millis();
    if (!increaseLong && millisDiff(millis(), increaseStart) > 1000) { 
      increaseLong = true; beep(BEEP_BUTTON_FREQ, 100); 
    }
    if (increaseLong && millisDiff(millis(), lastAutoInc) > 200) { 
      lastAutoInc = millis(); incrementValue(); 
    }
  } else {
    if (increaseStart > 0 && !increaseLong) incrementValue();
    increaseStart = 0; increaseLong = false;
  }

  if (!digitalRead(DECREASE_PIN)) {
    if (!decreaseStart) decreaseStart = millis();
    if (!decreaseLong && millisDiff(millis(), decreaseStart) > 1000) { 
      decreaseLong = true; beep(BEEP_BUTTON_FREQ, 100); 
    }
    if (decreaseLong && millisDiff(millis(), lastAutoDec) > 200) { 
      lastAutoDec = millis(); decrementValue(); 
    }
  } else {
    if (decreaseStart > 0 && !decreaseLong) decrementValue();
    decreaseStart = 0; decreaseLong = false;
  }
}

// ========== ALARM / TIMER / EXAM ==========
void checkAlarm() {
  if (!alarmEnabled || examEnabled || styleModeActive || clockOff || alarmRinging) return;
  uint32_t currentDay = now.unixtime() / 86400UL;
  if (alarmSkipDay == currentDay) return;

  uint8_t alarmHour24 = alarmHour12;
  if (alarmAM)  alarmHour24 = (alarmHour12 == 12) ? 0 : alarmHour12;
  else          alarmHour24 = (alarmHour12 == 12) ? 12 : alarmHour12 + 12;

  if (now.hour() == alarmHour24 && now.minute() == alarmMinute && now.second() == 0) {
    alarmRinging      = true;
    timeOverStartTime = millis();
    mode              = 10;
    displayNeedsUpdate = true;
    initialDraw       = true;
    longBeep(BEEP_ALARM_FREQ);
  }
}

void updateStopwatch() {
  if (!stopwatchRunning || clockOff) return;
  unsigned long elapsed = millisDiff(millis(), stopwatchStartTime);
  if (elapsed < stopwatchTotalTime) {
    unsigned long rem = stopwatchTotalTime - elapsed;
    updateDisplayedStopwatchTime(rem / 3600000, (rem % 3600000) / 60000, (rem % 60000) / 1000);
    if (isBeepSwitchOn()) {
      static uint8_t lastSwSec = 255;
      uint8_t s = (rem % 60000) / 1000;
      if (s != lastSwSec) { lastSwSec = s; beep(BEEP_SECOND_FREQ, 60); }
    }
  } else {
    stopwatchRunning = false; stopwatchOver = true;
    timeOverStartTime = millis();
    mode = 11; displayNeedsUpdate = true; initialDraw = true;
    stopwatchInitialDraw = true;
    longBeep(BEEP_STOPWATCH_FREQ);
  }
}

void checkExamEvents() {
  if (!examEnabled || clockOff) return;
  static uint8_t lastExamSecond = 255;
  uint8_t currentSecond = now.second();
  if (currentSecond == lastExamSecond) return;
  lastExamSecond = currentSecond;

  uint32_t startMins = (uint32_t)examStartHour * 60 + examStartMin;
  uint32_t endMins   = (uint32_t)examEndHour   * 60 + examEndMin;
  bool crossDay = endMins < startMins;
  if (crossDay) endMins += 1440;

  uint32_t currMins   = (uint32_t)now.hour() * 60 + now.minute();
  uint32_t currAdjust = currMins;
  if (crossDay && currMins < (startMins % 1440)) currAdjust += 1440;

  if (currAdjust >= endMins) return;
  uint32_t remainingTotalMins = endMins - currAdjust;

  if (remainingTotalMins == 1) beep(BEEP_STOPWATCH_FREQ, 60);

  if (currentSecond == 0) {
    if (!examStarted && now.hour() == examStartHour && now.minute() == examStartMin) {
      examAlertActive = true; examAlertStart = millis();
      safeStringCopy(examAlertMessage, "START", sizeof(examAlertMessage));
      beep(BEEP_STOPWATCH_FREQ, 5000); examStarted = true; saveExamToEEPROM();
    }
    if (examStarted && now.hour() == examEndHour && now.minute() == examEndMin) {
      examAlertActive = true; examAlertStart = millis();
      safeStringCopy(examAlertMessage, "TIME UP", sizeof(examAlertMessage));
      beep(BEEP_STOPWATCH_FREQ, 5000);
    }
    if (examStarted) {
      uint32_t minsFromStart = currAdjust - startMins;
      if (minsFromStart % 60 == 0 && minsFromStart > 0 && currAdjust < endMins) {
        snprintf(examAlertMessage, sizeof(examAlertMessage), "REM %d:%02d",
                 remainingTotalMins / 60, remainingTotalMins % 60);
        examAlertActive = true; examAlertStart = millis();
        beep(BEEP_STOPWATCH_FREQ, 5000);
      }
      if (remainingTotalMins == 30 || remainingTotalMins == 15 ||
          remainingTotalMins == 5  || remainingTotalMins == 1) {
        snprintf(examAlertMessage, sizeof(examAlertMessage), "REM %d:%02d",
                 remainingTotalMins / 60, remainingTotalMins % 60);
        examAlertActive = true; examAlertStart = millis();
        beep(BEEP_STOPWATCH_FREQ, 5000);
      }
    }
  }
}

void updateExamAlert() {
  if (examAlertActive && (millisDiff(millis(), examAlertStart) >= 5000)) {
    stopBuzzer(); examAlertActive = false; alertDisplayed = false; initialDraw = true;
    if (strncmp(examAlertMessage, "TIME UP", 7) == 0) {
      examEnabled = examStarted = false; saveExamToEEPROM();
    }
  }
}

void handleTimeOverTimeout() {
  if ((mode == 10 || mode == 11) && (millisDiff(millis(), timeOverStartTime) > 180000UL)) {
    stopBuzzer();
    if (mode == 10) alarmRinging = false;
    else            stopwatchOver = false;
    mode = 0; initialDraw = true; displayNeedsUpdate = true;
  }
}

// ========== GRAPHIC ANIMATIONS ==========
bool graphicMidline1(bool bInit) {
  if (bInit) { resetMatrix(); bInit = false; }
  display.getGraphicObject()->control(MD_MAX72XX::UPDATE, MD_MAX72XX::OFF);
  for (uint8_t j = 0; j < MAX_DEVICES; j++) {
    display.getGraphicObject()->setRow(j, 3, 0xff);
    display.getGraphicObject()->setRow(j, 4, 0xff);
  }
  display.getGraphicObject()->control(MD_MAX72XX::UPDATE, MD_MAX72XX::ON);
  return bInit;
}

bool graphicMidline2(bool bInit) {
  static uint8_t idx = 0; static int8_t idOffs = 1;
  if (bInit || speedChanged) {
    if (bInit) { resetMatrix(); idx = 0; idOffs = 1; }
    bInit = false; speedChanged = false;
  }
  if (millisDiff(millis(), prevTimeAnim) < getEffectiveSpeed()) return bInit;
  prevTimeAnim = millis();
  display.getGraphicObject()->control(MD_MAX72XX::UPDATE, MD_MAX72XX::OFF);
  for (uint8_t j = 0; j < MAX_DEVICES; j++) {
    display.getGraphicObject()->setRow(j, idx, 0x00);
    display.getGraphicObject()->setRow(j, 7-idx, 0x00);
  }
  idx += idOffs;
  if (idx == 0 || idx == 3) idOffs = -idOffs;
  for (uint8_t j = 0; j < MAX_DEVICES; j++) {
    display.getGraphicObject()->setRow(j, idx, 0xff);
    display.getGraphicObject()->setRow(j, 7-idx, 0xff);
  }
  display.getGraphicObject()->control(MD_MAX72XX::UPDATE, MD_MAX72XX::ON);
  return bInit;
}

bool graphicScanner(bool bInit) {
  const uint8_t width = 3; static uint8_t idx = 0; static int8_t idOffs = 1;
  if (bInit || speedChanged) { if (bInit) { resetMatrix(); idx = 0; idOffs = 1; } bInit = false; speedChanged = false; }
  if (millisDiff(millis(), prevTimeAnim) < getEffectiveSpeed()) return bInit;
  prevTimeAnim = millis();
  display.getGraphicObject()->control(MD_MAX72XX::UPDATE, MD_MAX72XX::OFF);
  for (uint8_t i = 0; i < width; i++) display.getGraphicObject()->setColumn(idx+i, 0);
  idx += idOffs;
  if (idx == 0 || idx + width == display.getGraphicObject()->getColumnCount()) idOffs = -idOffs;
  for (uint8_t i = 0; i < width; i++) display.getGraphicObject()->setColumn(idx+i, 0xff);
  display.getGraphicObject()->control(MD_MAX72XX::UPDATE, MD_MAX72XX::ON);
  return bInit;
}

bool graphicRandom(bool bInit) {
  if (bInit || speedChanged) { if (bInit) resetMatrix(); bInit = false; speedChanged = false; }
  if (millisDiff(millis(), prevTimeAnim) < getEffectiveSpeed()) return bInit;
  prevTimeAnim = millis();
  display.getGraphicObject()->control(MD_MAX72XX::UPDATE, MD_MAX72XX::OFF);
  for (uint8_t i = 0; i < display.getGraphicObject()->getColumnCount(); i++)
    display.getGraphicObject()->setColumn(i, (uint8_t)random(255));
  display.getGraphicObject()->control(MD_MAX72XX::UPDATE, MD_MAX72XX::ON);
  return bInit;
}

bool graphicSpectrum1(bool bInit) {
  if (bInit || speedChanged) { if (bInit) resetMatrix(); bInit = false; speedChanged = false; }
  if (millisDiff(millis(), prevTimeAnim) < getEffectiveSpeed()) return bInit;
  prevTimeAnim = millis();
  display.getGraphicObject()->control(MD_MAX72XX::UPDATE, MD_MAX72XX::OFF);
  for (uint8_t i = 0; i < MAX_DEVICES; i++) {
    uint8_t r = random(8), cd = 0;
    for (uint8_t j = 0; j < r; j++) cd |= (1 << j);
    for (uint8_t j = 1; j < 7; j++) display.getGraphicObject()->setColumn(i, j, ~cd);
  }
  display.getGraphicObject()->control(MD_MAX72XX::UPDATE, MD_MAX72XX::ON);
  return bInit;
}

bool graphicSpectrum2(bool bInit) {
  if (bInit || speedChanged) { if (bInit) resetMatrix(); bInit = false; speedChanged = false; }
  if (millisDiff(millis(), prevTimeAnim) < getEffectiveSpeed()) return bInit;
  prevTimeAnim = millis();
  display.getGraphicObject()->control(MD_MAX72XX::UPDATE, MD_MAX72XX::OFF);
  for (uint8_t i = 0; i < display.getGraphicObject()->getColumnCount(); i++) {
    uint8_t r = random(8), cd = 0;
    for (uint8_t j = 0; j < r; j++) cd |= (1 << j);
    display.getGraphicObject()->setColumn(i, ~cd);
  }
  display.getGraphicObject()->control(MD_MAX72XX::UPDATE, MD_MAX72XX::ON);
  return bInit;
}

bool graphicHeartbeat(bool bInit) {
  #define BASELINE_ROW 4
  static uint8_t state; static uint8_t r, c; static bool bPoint;
  if (bInit || speedChanged) {
    if (bInit) {
      resetMatrix(); state = 0; r = BASELINE_ROW;
      c = display.getGraphicObject()->getColumnCount()-1; bPoint = true;
    }
    bInit = false; speedChanged = false;
  }
  if (millisDiff(millis(), prevTimeAnim) < getEffectiveSpeed()) return bInit;
  prevTimeAnim = millis();
  display.getGraphicObject()->setPoint(r, c, bPoint);
  switch (state) {
    case 0: if (c == display.getGraphicObject()->getColumnCount()/2+8) state=1; c--; break;
    case 1: if (r!=0) {r--;c--;} else state=2; break;
    case 2: if (r!=7) {r++;c--;} else state=3; break;
    case 3: if (r!=BASELINE_ROW) {r--;c--;} else state=4; break;
    case 4: if (c==0) {c=display.getGraphicObject()->getColumnCount()-1; bPoint=!bPoint; state=0;} else c--; break;
    default: state=0;
  }
  return bInit;
}

bool graphicFade(bool bInit) {
  static uint8_t intensity = 0; static int8_t iOffs = 1;
  uint8_t maxBright = (currentGlobalBrightness > 0) ? currentGlobalBrightness : 5;
  if (bInit || speedChanged) {
    if (bInit) {
      resetMatrix(); intensity = 0;
      display.getGraphicObject()->control(MD_MAX72XX::INTENSITY, intensity);
      display.getGraphicObject()->control(MD_MAX72XX::UPDATE, MD_MAX72XX::OFF);
      for (uint8_t i = 0; i < display.getGraphicObject()->getColumnCount(); i++)
        display.getGraphicObject()->setColumn(i, 0xff);
      display.getGraphicObject()->control(MD_MAX72XX::UPDATE, MD_MAX72XX::ON);
    }
    bInit = false; speedChanged = false;
  }
  if (millisDiff(millis(), prevTimeAnim) < getEffectiveSpeed()) return bInit;
  prevTimeAnim = millis();
  intensity += iOffs;
  if (intensity == 0 || intensity >= maxBright) iOffs = -iOffs;
  if (intensity > maxBright) intensity = maxBright;
  display.getGraphicObject()->control(MD_MAX72XX::INTENSITY, intensity);
  return bInit;
}

bool graphicHearts(bool bInit) {
  #define NUM_HEARTS 2
  const uint8_t heartFull[]  = {0x1c,0x3e,0x7e,0xfc};
  const uint8_t heartEmpty[] = {0x1c,0x22,0x42,0x84};
  const uint8_t offset   = display.getGraphicObject()->getColumnCount()/(NUM_HEARTS+1);
  const uint8_t dataSize = sizeof(heartFull)/sizeof(heartFull[0]);
  static bool bEmpty;
  if (bInit || speedChanged) { if (bInit) { resetMatrix(); bEmpty = true; } bInit=false; speedChanged=false; }
  if (millisDiff(millis(), prevTimeAnim) < getEffectiveSpeed()) return bInit;
  prevTimeAnim = millis();
  display.getGraphicObject()->control(MD_MAX72XX::UPDATE, MD_MAX72XX::OFF);
  for (uint8_t h = 1; h <= NUM_HEARTS; h++) {
    for (uint8_t i = 0; i < dataSize; i++) {
      display.getGraphicObject()->setColumn((h*offset)-dataSize+i,    bEmpty?heartEmpty[i]:heartFull[i]);
      display.getGraphicObject()->setColumn((h*offset)+dataSize-i-1,  bEmpty?heartEmpty[i]:heartFull[i]);
    }
  }
  display.getGraphicObject()->control(MD_MAX72XX::UPDATE, MD_MAX72XX::ON);
  bEmpty = !bEmpty;
  return bInit;
}

bool graphicBounceBall(bool bInit) {
  static uint8_t idx = 0; static int8_t idOffs = 1;
  if (bInit || speedChanged) { if (bInit) { resetMatrix(); idx=0; idOffs=1; } bInit=false; speedChanged=false; }
  if (millisDiff(millis(), prevTimeAnim) < getEffectiveSpeed()) return bInit;
  prevTimeAnim = millis();
  display.getGraphicObject()->control(MD_MAX72XX::UPDATE, MD_MAX72XX::OFF);
  display.getGraphicObject()->setColumn(idx, 0);
  display.getGraphicObject()->setColumn(idx+1, 0);
  idx += idOffs;
  if (idx == 0 || idx == display.getGraphicObject()->getColumnCount()-2) idOffs = -idOffs;
  display.getGraphicObject()->setColumn(idx, 0x18);
  display.getGraphicObject()->setColumn(idx+1, 0x18);
  display.getGraphicObject()->control(MD_MAX72XX::UPDATE, MD_MAX72XX::ON);
  return bInit;
}

bool graphicWiper(bool bInit) {
  static uint8_t idx = 0; static int8_t idOffs = 1;
  if (bInit || speedChanged) { if (bInit) { resetMatrix(); idx=0; idOffs=1; } bInit=false; speedChanged=false; }
  if (millisDiff(millis(), prevTimeAnim) < getEffectiveSpeed()) return bInit;
  prevTimeAnim = millis();
  display.getGraphicObject()->setColumn(idx, idOffs==1 ? 0xff : 0);
  idx += idOffs;
  if (idx == 0 || idx == display.getGraphicObject()->getColumnCount()) idOffs = -idOffs;
  return bInit;
}

bool graphicScroller(bool bInit) {
  const uint8_t width = 3;
  const uint8_t offset = display.getGraphicObject()->getColumnCount()/3;
  static uint8_t idx = 0;
  if (bInit || speedChanged) { if (bInit) { resetMatrix(); idx=0; } bInit=false; speedChanged=false; }
  if (millisDiff(millis(), prevTimeAnim) < getEffectiveSpeed()) return bInit;
  prevTimeAnim = millis();
  display.getGraphicObject()->control(MD_MAX72XX::UPDATE, MD_MAX72XX::OFF);
  display.getGraphicObject()->transform(MD_MAX72XX::TSL);
  display.getGraphicObject()->setColumn(0, (idx>=0 && idx<width) ? 0xff : 0);
  if (++idx == offset) idx = 0;
  display.getGraphicObject()->control(MD_MAX72XX::UPDATE, MD_MAX72XX::ON);
  return bInit;
}

bool graphicEyes(bool bInit) {
  #define NUM_EYES 2
  const uint8_t eyeOpen[]  = {0x18,0x3c,0x66,0x66};
  const uint8_t eyeClose[] = {0x18,0x3c,0x3c,0x3c};
  const uint8_t offset   = display.getGraphicObject()->getColumnCount()/(NUM_EYES+1);
  const uint8_t dataSize = sizeof(eyeOpen)/sizeof(eyeOpen[0]);
  if (bInit || speedChanged) { if (bInit) resetMatrix(); bInit=false; speedChanged=false; }
  if (millisDiff(millis(), prevTimeAnim) < getEffectiveSpeed()) return bInit;
  prevTimeAnim = millis();
  bool bOpen = (random(1000) > 100);
  display.getGraphicObject()->control(MD_MAX72XX::UPDATE, MD_MAX72XX::OFF);
  for (uint8_t e = 1; e <= NUM_EYES; e++)
    for (uint8_t i = 0; i < dataSize; i++) {
      display.getGraphicObject()->setColumn((e*offset)-dataSize+i,   bOpen?eyeOpen[i]:eyeClose[i]);
      display.getGraphicObject()->setColumn((e*offset)+dataSize-i-1, bOpen?eyeOpen[i]:eyeClose[i]);
    }
  display.getGraphicObject()->control(MD_MAX72XX::UPDATE, MD_MAX72XX::ON);
  return bInit;
}

bool graphicArrowScroll(bool bInit) {
  const uint8_t arrow[]   = {0x3c,0x66,0xc3,0x99};
  const uint8_t dataSize  = sizeof(arrow)/sizeof(arrow[0]);
  static uint8_t idx = 0;
  if (bInit || speedChanged) { if (bInit) { resetMatrix(); idx=0; } bInit=false; speedChanged=false; }
  if (millisDiff(millis(), prevTimeAnim) < getEffectiveSpeed()) return bInit;
  prevTimeAnim = millis();
  display.getGraphicObject()->control(MD_MAX72XX::UPDATE, MD_MAX72XX::OFF);
  display.getGraphicObject()->transform(MD_MAX72XX::TSL);
  display.getGraphicObject()->setColumn(0, arrow[idx++]);
  if (idx == dataSize) idx = 0;
  display.getGraphicObject()->control(MD_MAX72XX::UPDATE, MD_MAX72XX::ON);
  return bInit;
}

bool graphicInvader(bool bInit) {
  const uint8_t inv1[] = {0x0e,0x98,0x7d,0x36,0x3c};
  const uint8_t inv2[] = {0x70,0x18,0x7d,0xb6,0x3c};
  const uint8_t dataSize = sizeof(inv1)/sizeof(inv1[0]);
  static int8_t idx; static bool iType;
  if (bInit || speedChanged) { if (bInit) { resetMatrix(); idx=-dataSize; iType=false; } bInit=false; speedChanged=false; }
  if (millisDiff(millis(), prevTimeAnim) < getEffectiveSpeed()) return bInit;
  prevTimeAnim = millis();
  display.getGraphicObject()->control(MD_MAX72XX::UPDATE, MD_MAX72XX::OFF);
  display.getGraphicObject()->clear();
  for (uint8_t i=0; i<dataSize; i++) {
    display.getGraphicObject()->setColumn(idx-dataSize+i,   iType?inv1[i]:inv2[i]);
    display.getGraphicObject()->setColumn(idx+dataSize-i-1, iType?inv1[i]:inv2[i]);
  }
  idx++;
  if (idx == (int8_t)(display.getGraphicObject()->getColumnCount() + dataSize*2)) bInit = true;
  iType = !iType;
  display.getGraphicObject()->control(MD_MAX72XX::UPDATE, MD_MAX72XX::ON);
  return bInit;
}

bool graphicPacman(bool bInit) {
  #define MAX_FRAMES    4
  #define PM_DATA_WIDTH 18
  const uint8_t pacman[MAX_FRAMES][PM_DATA_WIDTH] = {
    {0x3c,0x7e,0x7e,0xff,0xe7,0xc3,0x81,0x00,0x00,0x00,0x00,0xfe,0x7b,0xf3,0x7f,0xfb,0x73,0xfe},
    {0x3c,0x7e,0xff,0xff,0xe7,0xe7,0x42,0x00,0x00,0x00,0x00,0xfe,0x7b,0xf3,0x7f,0xfb,0x73,0xfe},
    {0x3c,0x7e,0xff,0xff,0xff,0xe7,0x66,0x24,0x00,0x00,0x00,0xfe,0x7b,0xf3,0x7f,0xfb,0x73,0xfe},
    {0x3c,0x7e,0xff,0xff,0xff,0xff,0x7e,0x3c,0x00,0x00,0x00,0xfe,0x7b,0xf3,0x7f,0xfb,0x73,0xfe},
  };
  static int16_t idx; static uint8_t frame, deltaFrame;
  if (bInit || speedChanged) {
    if (bInit) { resetMatrix(); idx=-1; frame=0; deltaFrame=1; }
    bInit=false; speedChanged=false;
  }
  if (millisDiff(millis(), prevTimeAnim) < getEffectiveSpeed()) return bInit;
  prevTimeAnim = millis();
  display.getGraphicObject()->control(MD_MAX72XX::UPDATE, MD_MAX72XX::OFF);
  display.getGraphicObject()->clear();
  for (uint8_t i=0; i<PM_DATA_WIDTH; i++) display.getGraphicObject()->setColumn(idx-PM_DATA_WIDTH+i, 0);
  idx++;
  for (uint8_t i=0; i<PM_DATA_WIDTH; i++) display.getGraphicObject()->setColumn(idx-PM_DATA_WIDTH+i, pacman[frame][i]);
  frame += deltaFrame;
  if (frame == 0 || frame == MAX_FRAMES-1) deltaFrame = -deltaFrame;
  if (idx == display.getGraphicObject()->getColumnCount()+PM_DATA_WIDTH) bInit = true;
  display.getGraphicObject()->control(MD_MAX72XX::UPDATE, MD_MAX72XX::ON);
  return bInit;
}

bool graphicArrowRotate(bool bInit) {
  static uint16_t idx;
  uint8_t arrow[8] = {0b00000000,0b00011000,0b00111100,0b01111110,0b00011000,0b00011000,0b00011000,0b00000000};
  MD_MAX72XX::transformType_t t[] = {
    MD_MAX72XX::TRC, MD_MAX72XX::TRC,
    MD_MAX72XX::TSR,MD_MAX72XX::TSR,MD_MAX72XX::TSR,MD_MAX72XX::TSR,MD_MAX72XX::TSR,MD_MAX72XX::TSR,MD_MAX72XX::TSR,MD_MAX72XX::TSR,
    MD_MAX72XX::TRC, MD_MAX72XX::TRC,
    MD_MAX72XX::TSL,MD_MAX72XX::TSL,MD_MAX72XX::TSL,MD_MAX72XX::TSL,MD_MAX72XX::TSL,MD_MAX72XX::TSL,MD_MAX72XX::TSL,MD_MAX72XX::TSL,
    MD_MAX72XX::TRC,
  };
  if (bInit || speedChanged) {
    if (bInit) {
      resetMatrix(); idx = 0;
      display.getGraphicObject()->control(MD_MAX72XX::UPDATE, MD_MAX72XX::OFF);
      for (uint8_t j=0; j<display.getGraphicObject()->getDeviceCount(); j++)
        display.getGraphicObject()->setBuffer(((j+1)*8)-1, 8, arrow);
      display.getGraphicObject()->control(MD_MAX72XX::UPDATE, MD_MAX72XX::ON);
    }
    bInit=false; speedChanged=false;
  }
  if (millisDiff(millis(), prevTimeAnim) < getEffectiveSpeed()) return bInit;
  prevTimeAnim = millis();
  display.getGraphicObject()->control(MD_MAX72XX::WRAPAROUND, MD_MAX72XX::ON);
  display.getGraphicObject()->transform(t[idx++]);
  display.getGraphicObject()->control(MD_MAX72XX::WRAPAROUND, MD_MAX72XX::OFF);
  if (idx == sizeof(t)/sizeof(t[0])) bInit = true;
  return bInit;
}

bool graphicSinewave(bool bInit) {
  static uint8_t curWave = 0; static uint8_t idx = 1;
  #define SW_DATA_WIDTH 11
  const uint8_t waves[][SW_DATA_WIDTH] = {
    {9,8,6,1,6,24,96,128,96,16,0},
    {6,12,2,1,2,12,48,64,48,0,0},
    {10,12,2,1,2,12,48,64,128,64,48},
  };
  const uint8_t WAVE_COUNT = sizeof(waves)/(SW_DATA_WIDTH*sizeof(uint8_t));
  if (bInit || speedChanged) { if (bInit) { resetMatrix(); idx=1; } bInit=false; speedChanged=false; }
  if (millisDiff(millis(), prevTimeAnim) < getEffectiveSpeed()) return bInit;
  prevTimeAnim = millis();
  display.getGraphicObject()->control(MD_MAX72XX::WRAPAROUND, MD_MAX72XX::ON);
  display.getGraphicObject()->transform(MD_MAX72XX::TSL);
  display.getGraphicObject()->setColumn(0, waves[curWave][idx++]);
  if (idx > waves[curWave][0]) { curWave = random(WAVE_COUNT); idx = 1; }
  display.getGraphicObject()->control(MD_MAX72XX::WRAPAROUND, MD_MAX72XX::OFF);
  return bInit;
}

bool graphicSnake(bool bInit) {
  static uint8_t snakeLength = 4; static uint8_t snakePos = 0; static int8_t snakeDir = 1;
  if (bInit || speedChanged) { if (bInit) { resetMatrix(); snakePos=0; snakeDir=1; } bInit=false; speedChanged=false; }
  if (millisDiff(millis(), prevTimeAnim) < getEffectiveSpeed()) return bInit;
  display.getGraphicObject()->control(MD_MAX72XX::UPDATE, MD_MAX72XX::OFF);
  display.getGraphicObject()->clear();
  snakePos += snakeDir;
  if (snakePos >= display.getGraphicObject()->getColumnCount()-snakeLength || snakePos == 0) snakeDir=-snakeDir;
  for (uint8_t i=0; i<snakeLength; i++)
    if (snakePos+i < display.getGraphicObject()->getColumnCount())
      for (uint8_t row=1; row<7; row++)
        display.getGraphicObject()->setPoint(row, snakePos+i, true);
  display.getGraphicObject()->control(MD_MAX72XX::UPDATE, MD_MAX72XX::ON);
  prevTimeAnim = millis();
  return bInit;
}

bool graphicSpaceInvader(bool bInit) {
  return graphicInvader(bInit);
}

bool graphicScrollingBar(bool bInit) {
  return graphicScroller(bInit);
}

// ========== DAFT PUNK SEQUENCE ==========
void runDaftPunkAnimations() {
  static boolean changeState = false;
  uint16_t animSpeed = getEffectiveSpeed();
  if (millisDiff(millis(), prevTimeDemo) >= 1000) {
    prevTimeDemo = millis();
    if (--timeDemo == 0) { timeDemo = 6; changeState = true; }
  }
  if (changeState || speedChanged) { currentState++; restartAnim = true; changeState = false; speedChanged = false; }
  switch (currentState) {
    case 0: case 19: case 20: case 21: case 22: case 23: {
      uint8_t mi = (currentState == 0) ? 0 :
                   (currentState == 19) ? 1 :
                   (currentState == 20) ? 2 :
                   (currentState == 21) ? 3 :
                   (currentState == 22) ? 4 : 5;
      if (restartAnim) {
        display.displayText(daftMessages[mi], PA_CENTER, animSpeed, 0, PA_SCROLL_LEFT, PA_SCROLL_LEFT);
        restartAnim = false;
      }
      if (display.displayAnimate()) { display.displayReset(); restartAnim = true; }
      break;
    }
    case 1:  restartAnim = graphicMidline1(restartAnim);   break;
    case 2:  restartAnim = graphicMidline2(restartAnim);   break;
    case 3:  restartAnim = graphicScanner(restartAnim);    break;
    case 4:  restartAnim = graphicRandom(restartAnim);     break;
    case 5:  restartAnim = graphicFade(restartAnim);       break;
    case 6:  restartAnim = graphicSpectrum1(restartAnim);  break;
    case 7:  restartAnim = graphicHeartbeat(restartAnim);  break;
    case 8:  restartAnim = graphicHearts(restartAnim);     break;
    case 9:  restartAnim = graphicEyes(restartAnim);       break;
    case 10: restartAnim = graphicBounceBall(restartAnim); break;
    case 11: restartAnim = graphicArrowScroll(restartAnim);break;
    case 12: restartAnim = graphicScroller(restartAnim);   break;
    case 13: restartAnim = graphicWiper(restartAnim);      break;
    case 14: restartAnim = graphicInvader(restartAnim);    break;
    case 15: restartAnim = graphicPacman(restartAnim);     break;
    case 16: restartAnim = graphicArrowRotate(restartAnim);break;
    case 17: restartAnim = graphicSpectrum2(restartAnim);  break;
    case 18: restartAnim = graphicSinewave(restartAnim);   break;
    default: currentState = 0; restartAnim = true; break;
  }
}

// ========== SPECIFIC ANIMATION RUNNER ==========
void runSpecificAnimation() {
  if (specificAnimation >= 2 && specificAnimation <= 20 &&
      graphicAnimations[specificAnimation] != NULL) {
    restartAnim = graphicAnimations[specificAnimation](restartAnim);
  } else {
    specificAnimationMode = false;
  }
}

// ========== TEXT EFFECT RUNNER ==========
void runTextEffect() {
  if (speedChanged && (millisDiff(millis(), lastSpeedChange) > 100)) {
    display.displayReset();
    safeStringCopy(curMessage, newMessage, sizeof(curMessage));
    newMessageAvailable = true;
    speedChanged = false;
  }
  if (newMessageAvailable) {
    display.displayReset();
    safeStringCopy(curMessage, newMessage, sizeof(curMessage));
    newMessageAvailable = false;
    uint16_t es = getEffectiveSpeed();
    switch (currentTextStyle) {
      case 1:  display.displayText(curMessage, PA_CENTER, 0,  0, PA_PRINT,          PA_NO_EFFECT);      break;
      case 2:  display.displayText(curMessage, PA_CENTER, es, 0, PA_OPENING,        PA_CLOSING);         break;
      case 3:  display.displayText(curMessage, PA_CENTER, es, 2000, PA_CLOSING,     PA_OPENING);         break;
      case 4:  display.displayText(curMessage, PA_LEFT,   es, 0, PA_SCROLL_LEFT,    PA_SCROLL_LEFT);     break;
      case 5:  display.displayText(curMessage, PA_RIGHT,  es, 0, PA_SCROLL_RIGHT,   PA_SCROLL_RIGHT);    break;
      case 6:  display.displayText(curMessage, PA_CENTER, es, 0, PA_SCROLL_UP,      PA_SCROLL_UP);       break;
      case 7:  display.displayText(curMessage, PA_CENTER, es, 0, PA_SCROLL_DOWN,    PA_SCROLL_DOWN);     break;
      case 8:  display.displayText(curMessage, PA_CENTER, es, 0, PA_WIPE,           PA_WIPE);            break;
      case 9:  display.displayText(curMessage, PA_CENTER, es, 0, PA_WIPE_CURSOR,    PA_WIPE_CURSOR);     break;
      case 10: display.displayText(curMessage, PA_CENTER, es, 0, PA_OPENING,        PA_OPENING);         break;
      case 11: display.displayText(curMessage, PA_CENTER, es,1000,PA_OPENING_CURSOR,PA_CLOSING_CURSOR);  break;
      case 12: display.displayText(curMessage, PA_CENTER, es, 0, PA_SCAN_HORIZ,     PA_SCAN_HORIZ);      break;
      case 13: display.displayText(curMessage, PA_CENTER, es, 0, PA_BLINDS,         PA_BLINDS);          break;
      case 14: display.displayText(curMessage, PA_CENTER, es, 0, PA_DISSOLVE,       PA_DISSOLVE);        break;
      case 15: display.displayText(curMessage, PA_CENTER, es, 0, PA_MESH,           PA_MESH);            break;
      case 16: display.displayText(curMessage, PA_CENTER, es, 0, PA_FADE,           PA_FADE);            break;
      case 17: display.displayText(curMessage, PA_CENTER, es, 0, PA_SCROLL_UP_LEFT, PA_SCROLL_UP_LEFT);  break;
      case 18: display.displayText(curMessage, PA_CENTER, es, 0, PA_SCROLL_UP_RIGHT,PA_SCROLL_UP_RIGHT); break;
      case 19: display.displayText(curMessage, PA_CENTER, es, 0, PA_GROW_UP,        PA_GROW_UP);         break;
      case 20: display.displayText(curMessage, PA_CENTER, es,2000,PA_GROW_DOWN,     PA_GROW_DOWN);       break;
      case 21: display.displayText(curMessage, PA_CENTER, 0,  0, PA_PRINT,          PA_NO_EFFECT);       break;
      case 22: display.displayText(curMessage, PA_CENTER, es, 0, PA_SCAN_VERT,      PA_SCAN_VERT);       break;
      case 23: display.displayText(curMessage, PA_CENTER, es, 0, PA_SCROLL_LEFT,    PA_SCROLL_RIGHT);    break;
      case 24: display.displayText(curMessage, PA_CENTER, es, 0, PA_SCROLL_UP,      PA_SCROLL_DOWN);     break;
      case 25: display.displayText(curMessage, PA_CENTER, es, 0, PA_SCROLL_LEFT,    PA_SCROLL_LEFT);     break;
      case 26:
        display.displayClear(); display.getGraphicObject()->clear();
        drawLCDStaticText(newMessage);
        break;
      case 27:
        break;
      default: display.displayText(curMessage, PA_CENTER, es, 0, PA_SCROLL_LEFT, PA_SCROLL_LEFT); break;
    }
  }
  if (currentTextStyle == 26 || currentTextStyle == 27) return;
  if (display.displayAnimate()) display.displayReset();
}

void scrollText() {
  if (speedChanged && (millisDiff(millis(), lastSpeedChange) > 100)) {
    display.displayReset(); newMessageAvailable = true; speedChanged = false;
  }
  if (newMessageAvailable) {
    display.displayReset();
    safeStringCopy(curMessage, newMessage, sizeof(curMessage));
    newMessageAvailable = false;
    display.displayText(curMessage, PA_LEFT, getEffectiveSpeed(), 0, PA_SCROLL_LEFT, PA_SCROLL_LEFT);
  }
  if (display.displayAnimate()) display.displayReset();
}

void runClockMode() {
  if (millisDiff(millis(), lastSecond) >= 100) {
    updateTimeWithPreciseBeep();
    updateDisplayedClockTime();
    lastSecond = millis();
  }
}

// ========== TIME SET FUNCTIONS ==========
void setRTCFromBluetooth(const String &input) {
    if (input.startsWith("time set ")) {
        String timeStr = input.substring(9);
        int h = 0, m = 0, s = 0;
        
        int firstColon = timeStr.indexOf(':');
        int secondColon = timeStr.indexOf(':', firstColon + 1);
        
        if (secondColon != -1) {
            h = timeStr.substring(0, firstColon).toInt();
            m = timeStr.substring(firstColon + 1, secondColon).toInt();
            s = timeStr.substring(secondColon + 1).toInt();
        } else if (firstColon != -1) {
            h = timeStr.substring(0, firstColon).toInt();
            m = timeStr.substring(firstColon + 1).toInt();
            s = 0;
        } else {
            SerialBT.println("❌ Invalid format! Use HH:MM or HH:MM:SS");
            return;
        }
        
        if (h >= 0 && h <= 23 && m >= 0 && m <= 59 && s >= 0 && s <= 59) {
            now = rtc.now();
            rtc.adjust(DateTime(now.year(), now.month(), now.day(), h, m, s));
            SerialBT.print("✅ Time set to: ");
            SerialBT.print(h); SerialBT.print(":");
            if (m < 10) SerialBT.print("0");
            SerialBT.print(m); SerialBT.print(":");
            if (s < 10) SerialBT.print("0");
            SerialBT.println(s);
            beep(BEEP_BUTTON_FREQ, 200);
            initialDraw = true;
        } else {
            SerialBT.println("❌ Invalid time! Use HH:MM or HH:MM:SS (24hr format)");
        }
    }
}

void setRTCFromBluetoothDate(const String &input) {
    if (input.startsWith("date set ")) {
        String dateStr = input.substring(9);
        int d = 0, m = 0, y = 0;
        
        int firstSlash = dateStr.indexOf('/');
        int secondSlash = dateStr.indexOf('/', firstSlash + 1);
        
        if (firstSlash != -1 && secondSlash != -1) {
            d = dateStr.substring(0, firstSlash).toInt();
            m = dateStr.substring(firstSlash + 1, secondSlash).toInt();
            y = dateStr.substring(secondSlash + 1).toInt();
            
            if (d >= 1 && d <= 31 && m >= 1 && m <= 12 && y >= 2000 && y <= 2099) {
                now = rtc.now();
                rtc.adjust(DateTime(y, m, d, now.hour(), now.minute(), now.second()));
                SerialBT.print("✅ Date set to: ");
                SerialBT.print(d); SerialBT.print("/");
                if (m < 10) SerialBT.print("0");
                SerialBT.print(m); SerialBT.print("/");
                SerialBT.println(y);
                beep(BEEP_BUTTON_FREQ, 200);
                initialDraw = true;
            } else {
                SerialBT.println("❌ Invalid date! Use DD/MM/YYYY");
            }
        }
    }
}

void setRTCFromBluetoothDateTime(const String &input) {
    if (input.startsWith("datetime set ")) {
        String dtStr = input.substring(13);
        int spacePos = dtStr.indexOf(' ');
        
        if (spacePos != -1) {
            String datePart = dtStr.substring(0, spacePos);
            String timePart = dtStr.substring(spacePos + 1);
            
            int firstSlash = datePart.indexOf('/');
            int secondSlash = datePart.indexOf('/', firstSlash + 1);
            int firstColon = timePart.indexOf(':');
            int secondColon = timePart.indexOf(':', firstColon + 1);
            
            if (firstSlash != -1 && secondSlash != -1 && firstColon != -1) {
                int d = datePart.substring(0, firstSlash).toInt();
                int m = datePart.substring(firstSlash + 1, secondSlash).toInt();
                int y = datePart.substring(secondSlash + 1).toInt();
                
                int h = 0, mn = 0, s = 0;
                if (secondColon != -1) {
                    h = timePart.substring(0, firstColon).toInt();
                    mn = timePart.substring(firstColon + 1, secondColon).toInt();
                    s = timePart.substring(secondColon + 1).toInt();
                } else {
                    h = timePart.substring(0, firstColon).toInt();
                    mn = timePart.substring(firstColon + 1).toInt();
                    s = 0;
                }
                
                if (d >= 1 && d <= 31 && m >= 1 && m <= 12 && y >= 2000 && y <= 2099 &&
                    h >= 0 && h <= 23 && mn >= 0 && mn <= 59 && s >= 0 && s <= 59) {
                    rtc.adjust(DateTime(y, m, d, h, mn, s));
                    SerialBT.print("✅ DateTime set to: ");
                    SerialBT.print(d); SerialBT.print("/");
                    if (m < 10) SerialBT.print("0");
                    SerialBT.print(m); SerialBT.print("/");
                    SerialBT.print(y); SerialBT.print(" ");
                    SerialBT.print(h); SerialBT.print(":");
                    if (mn < 10) SerialBT.print("0");
                    SerialBT.print(mn); SerialBT.print(":");
                    if (s < 10) SerialBT.print("0");
                    SerialBT.println(s);
                    beep(BEEP_BUTTON_FREQ, 200);
                    initialDraw = true;
                } else {
                    SerialBT.println("❌ Invalid datetime! Use DD/MM/YYYY HH:MM:SS");
                }
            }
        }
    }
}

// ========== STYLE COMMAND PROCESSOR ==========
void processStyleCommand(const char *command) {
  beepBTCommand();

  #define ACTIVATE_SPECIFIC(num, name) do { \
    daftPunkMode=false; specificAnimationMode=true; textEffectMode=false; clockMode=false; \
    styleModeActive=true; specificAnimation=(num); restartAnim=true; resetMatrix(); \
    currentGlobalSpeed=0; \
    Serial.println(name " activated."); \
    if (passwordEntered) SerialBT.println(name " activated."); \
  } while(0)

  if      (strcmp(command,"style(0)") ==0) {
    daftPunkMode=false; specificAnimationMode=false; textEffectMode=false;
    clockMode=false; styleModeActive=true; resetMatrix();
    if (passwordEntered) SerialBT.println("Text scroll mode activated.");
  }
  else if (strcmp(command,"style(1)") ==0) {
    daftPunkMode=true; specificAnimationMode=false; textEffectMode=false;
    clockMode=false; styleModeActive=true; resetMatrix();
    currentState=0; restartAnim=true; timeDemo=6;
    if (passwordEntered) SerialBT.println("Daft Punk sequence activated.");
  }
  else if (strcmp(command,"style(2)") ==0)  ACTIVATE_SPECIFIC(2,  "Sound Spectrum 1");
  else if (strcmp(command,"style(3)") ==0)  ACTIVATE_SPECIFIC(3,  "Sound Spectrum 2");
  else if (strcmp(command,"style(4)") ==0)  ACTIVATE_SPECIFIC(4,  "Hearts");
  else if (strcmp(command,"style(5)") ==0)  ACTIVATE_SPECIFIC(5,  "Fade");
  else if (strcmp(command,"style(6)") ==0)  ACTIVATE_SPECIFIC(6,  "Scanner");
  else if (strcmp(command,"style(7)") ==0)  ACTIVATE_SPECIFIC(7,  "Snake");
  else if (strcmp(command,"style(8)") ==0)  ACTIVATE_SPECIFIC(8,  "Midline 2");
  else if (strcmp(command,"style(9)") ==0)  ACTIVATE_SPECIFIC(9,  "Heartbeat");
  else if (strcmp(command,"style(10)")==0)  ACTIVATE_SPECIFIC(10, "Sinewave");
  else if (strcmp(command,"style(11)")==0)  ACTIVATE_SPECIFIC(11, "Wiper");
  else if (strcmp(command,"style(12)")==0)  ACTIVATE_SPECIFIC(12, "Scanning Bar");
  else if (strcmp(command,"style(13)")==0)  ACTIVATE_SPECIFIC(13, "Pacman");
  else if (strcmp(command,"style(14)")==0)  ACTIVATE_SPECIFIC(14, "Bounce Ball");
  else if (strcmp(command,"style(15)")==0)  ACTIVATE_SPECIFIC(15, "Arrow Scroll");
  else if (strcmp(command,"style(16)")==0)  ACTIVATE_SPECIFIC(16, "Arrow Rotate");
  else if (strcmp(command,"style(17)")==0)  ACTIVATE_SPECIFIC(17, "Scroller Bar");
  else if (strcmp(command,"style(18)")==0)  ACTIVATE_SPECIFIC(18, "Space Invader");
  else if (strcmp(command,"style(19)")==0)  ACTIVATE_SPECIFIC(19, "Random Pattern");
  else if (strcmp(command,"style(20)")==0)  ACTIVATE_SPECIFIC(20, "Eyes Animation");
  else if (strncmp(command,"textstyle(",10)==0) {
    int style = atoi(command + 10);
    if (style >= 1 && style <= 27) {
      daftPunkMode=false; specificAnimationMode=false; textEffectMode=true;
      clockMode=false; styleModeActive=true; currentTextStyle=style;
      lcdStaticMode = (currentTextStyle == 26);
      const char *textStart = strchr(command, ')');
      if (textStart) {
        textStart++;
        safeStringCopy(newMessage, textStart, sizeof(newMessage));
        int len = strlen(newMessage);
        while (len > 0 && (newMessage[len-1]==' '||newMessage[len-1]=='\n'||newMessage[len-1]=='\r'))
          newMessage[--len] = '\0';
        if (style == 27 && len > 0 && newMessage[len-1] != '+' && len < (int)sizeof(newMessage)-1)
          { newMessage[len]='+'; newMessage[len+1]='\0'; }
      } else {
        safeStringCopy(newMessage, style==27 ? "TEXT+" : "TEXT", sizeof(newMessage));
      }
      newMessageAvailable = true;
      display.displayClear(); display.getGraphicObject()->clear(); display.displayReset();
      if (passwordEntered) { SerialBT.print("textstyle("); SerialBT.print(style); SerialBT.print(") "); SerialBT.println(newMessage); }
    }
  }
  else if (strcmp(command,"time(1)")==0) {
    daftPunkMode=false; specificAnimationMode=false; textEffectMode=false;
    clockMode=true; styleModeActive=true; resetMatrix();
    if (passwordEntered) SerialBT.println("Real time clock mode activated.");
  }
  #undef ACTIVATE_SPECIFIC
}

// ========== BLUETOOTH HANDLER ==========
void handleBluetooth() {
    static bool wasConnected = false;
    bool isConnected = SerialBT.hasClient();

    if (isConnected && !wasConnected) {
        btConnected = true; passwordEntered = false; passwordAsked = false;
        initialConnectionDone = false;
        askForPassword();
    }
    if (!isConnected && wasConnected) {
        btConnected = false; passwordEntered = false;
        passwordAsked = false; initialConnectionDone = false;
        passwordChangeState = PASSWORD_CHANGE_NONE;
    }
    wasConnected = isConnected;

    if (!SerialBT.available()) return;

    String input = SerialBT.readStringUntil('\n');
    input.trim();
    beepBTCommand();
    const char *command = input.c_str();

    // Cancel clock off for any non-clock-off command
    if (clockOff && input != "clock off" && !input.startsWith("clock off(")) {
        clockOff = false; clockOffUntil = 0; saveClockOffStatus();
        if (passwordEntered) SerialBT.println("Clock turned ON.");
    }

    // ===== TIME SET COMMANDS =====
    if (input.startsWith("time set ")) {
        if (passwordEntered) {
            setRTCFromBluetooth(input);
        } else {
            SerialBT.println("🔒 Please login first!");
        }
        return;
    }
    
    if (input.startsWith("date set ")) {
        if (passwordEntered) {
            setRTCFromBluetoothDate(input);
        } else {
            SerialBT.println("🔒 Please login first!");
        }
        return;
    }
    
    if (input.startsWith("datetime set ")) {
        if (passwordEntered) {
            setRTCFromBluetoothDateTime(input);
        } else {
            SerialBT.println("🔒 Please login first!");
        }
        return;
    }
    
    if (input == "time now" || input == "show time") {
        if (passwordEntered) {
            now = rtc.now();
            SerialBT.print("🕐 Current Time: ");
            SerialBT.print(now.hour()); SerialBT.print(":");
            if (now.minute() < 10) SerialBT.print("0");
            SerialBT.print(now.minute()); SerialBT.print(":");
            if (now.second() < 10) SerialBT.print("0");
            SerialBT.print(now.second());
            SerialBT.print("  📅 ");
            SerialBT.print(now.day()); SerialBT.print("/");
            if (now.month() < 10) SerialBT.print("0");
            SerialBT.print(now.month()); SerialBT.print("/");
            SerialBT.println(now.year());
        } else {
            SerialBT.println("🔒 Please login first!");
        }
        return;
    }
    // ===== END OF TIME SET COMMANDS =====

    if (passwordChangeState != PASSWORD_CHANGE_NONE) { processPasswordChange(input); return; }
    if (!passwordEntered) { processPassword(input); if (passwordEntered) initialConnectionDone = true; return; }
    if (input == "passwordchange") { startPasswordChangeProcess(); return; }

    if (strncmp(command,"style(",6)==0 || strncmp(command,"textstyle(",10)==0 || strncmp(command,"time(",5)==0) {
        processStyleCommand(command);
        if (strncmp(command,"textstyle(",10)==0) {
            const char *ts = strchr(command,')');
            if (ts) {
                ts++;
                safeStringCopy(lastSavedText, ts, sizeof(lastSavedText));
                int len = strlen(lastSavedText);
                while (len>0 && (lastSavedText[len-1]==' '||lastSavedText[len-1]=='\n'||lastSavedText[len-1]=='\r'))
                    lastSavedText[--len]='\0';
                saveLastTextToEEPROM(); textSavedFlag = true;
            }
        }
        return;
    }

    if (input=="clock 24"||input=="clock24") {
        use12HourFormat=false; saveHourFormatToEEPROM(); initialDraw=true; displayNeedsUpdate=true;
        now=rtc.now();
        SerialBT.print("24-hour format. Time: ");
        SerialBT.print(now.hour()); SerialBT.print(":"); if(now.minute()<10)SerialBT.print("0");
        SerialBT.print(now.minute()); SerialBT.print(":"); if(now.second()<10)SerialBT.print("0");
        SerialBT.println(now.second());
    }
    else if (input=="clock off") {
        clockOff=true; clockOffUntil=0; saveClockOffStatus(); clearDisplayCompletely();
        SerialBT.println("Clock OFF.");
    }
    else if (input.startsWith("clock off(")) {
        int si=input.indexOf('(')+1, ei=input.indexOf(')',si);
        if (ei!=-1) {
            String ds=input.substring(si,ei); int ci=ds.indexOf(':');
            if (ci!=-1) {
                uint8_t h=ds.substring(0,ci).toInt(), m=ds.substring(ci+1).toInt();
                if (h<=23&&m<=59) {
                    clockOffUntil=(unsigned long)now.unixtime()+(h*3600UL)+(m*60UL);
                    clockOff=true; saveClockOffStatus(); clearDisplayCompletely();
                    SerialBT.print("Clock OFF for "); SerialBT.print(h); SerialBT.print("h "); SerialBT.print(m); SerialBT.println("m.");
                }
            }
        }
    }
    else if (input=="clock on") {
        clockOff=false; clockOffUntil=0; use12HourFormat=true;
        saveHourFormatToEEPROM(); saveClockOffStatus(); resetToClockMode();
        SerialBT.println("Clock ON.");
    }
    else if (input.startsWith("bright(")) {
        int si=input.indexOf('(')+1, ei=input.indexOf(')',si);
        if (ei!=-1) {
            uint8_t b=input.substring(si,ei).toInt();
            if (b<=15) { currentGlobalBrightness=b; display.setIntensity(b); saveGlobalSettingsToEEPROM(); SerialBT.print("Brightness: "); SerialBT.println(b); }
        }
    }
    else if (input.startsWith("speed(")) {
        int si=input.indexOf('(')+1, ei=input.indexOf(')',si);
        if (ei!=-1) {
            uint16_t s=input.substring(si,ei).toInt();
            if (s>=10&&s<=5000) {
                currentGlobalSpeed=s; speedChanged=true; lastSpeedChange=millis();
                saveGlobalSettingsToEEPROM();
                SerialBT.print("Speed: "); SerialBT.print(s); SerialBT.println("ms");
            }
        }
    }
    else if (input=="timer off") { resetToClockMode(); SerialBT.println("Timer off."); }
    else if (input=="exam off"||input=="exam(off)") {
        examEnabled=examStarted=false; examAlertActive=false;
        EEPROM.write(EEPROM_EXAM_ENABLED,0); EEPROM.write(EEPROM_EXAM_STARTED,0);
        EEPROM.write(EEPROM_EXAM_MAGIC,0); EEPROM.commit();
        resetToClockMode(); SerialBT.println("Exam off.");
    }
    else if (input.startsWith("alarm(")) {
        if (input=="alarm(off)") {
            alarmSkipDay=now.unixtime()/86400UL; saveAlarmToEEPROM();
            if (alarmRinging){stopBuzzer();alarmRinging=false;} resetToClockMode();
            SerialBT.println("Today alarm skipped.");
        } else {
            int si=input.indexOf('(')+1,ei=input.indexOf(')',si);
            if (ei!=-1){
                String as=input.substring(si,ei); int ci=as.indexOf(':'); int spi=as.indexOf(' ',ci+3);
                if (ci!=-1&&spi!=-1){
                    alarmHour12=as.substring(0,ci).toInt(); alarmMinute=as.substring(ci+1,spi).toInt();
                    alarmAM=(as.substring(spi+1)=="AM");
                    if(alarmHour12>=1&&alarmHour12<=12&&alarmMinute<=59){alarmEnabled=true;saveAlarmToEEPROM();resetToClockMode();SerialBT.println("Alarm set.");}
                }
            }
        }
    }
    else if (input=="alarmoff") {
        alarmEnabled=false; saveAlarmToEEPROM();
        if(alarmRinging){stopBuzzer();alarmRinging=false;} resetToClockMode(); SerialBT.println("Alarm off.");
    }
    else if (input=="todayalarmoff") {
        alarmSkipDay=now.unixtime()/86400UL; saveAlarmToEEPROM();
        if(alarmRinging){stopBuzzer();alarmRinging=false;} resetToClockMode(); SerialBT.println("Today alarm skipped.");
    }
    else if (input.startsWith("timer(")) {
        if (input=="timer(off)") { stopwatchRunning=false; stopwatchOver=false; resetToClockMode(); SerialBT.println("Timer off."); }
        else {
            int si=input.indexOf('(')+1,ei=input.indexOf(')',si);
            if(ei!=-1){
                String ts=input.substring(si,ei); int fc=ts.indexOf(':'),sc=ts.indexOf(':',fc+1);
                if(fc!=-1){
                    stopwatchHours=ts.substring(0,fc).toInt();
                    stopwatchMinutes=(sc!=-1)?ts.substring(fc+1,sc).toInt():ts.substring(fc+1).toInt();
                    stopwatchSeconds=(sc!=-1)?ts.substring(sc+1).toInt():0;
                    stopwatchTotalTime=((uint32_t)stopwatchHours*3600000UL)+((uint32_t)stopwatchMinutes*60000UL)+((uint32_t)stopwatchSeconds*1000UL);
                    if(stopwatchTotalTime>0){
                        stopwatchStartTime=millis(); stopwatchRunning=true; stopwatchInitialDraw=true;
                        mode=9; initialDraw=true; displayNeedsUpdate=true;
                        display.displayClear(); display.getGraphicObject()->clear();
                        SerialBT.println("Timer started.");
                    }
                }
            }
        }
    }
    else if (input.startsWith("exam(")) {
        if (input=="exam(off)") { examEnabled=examStarted=false; examAlertActive=false; saveExamToEEPROM(); resetToClockMode(); SerialBT.println("Exam off."); }
        else {
            int si=input.indexOf('(')+1,ei=input.indexOf(')',si);
            if(ei!=-1){
                String es_=input.substring(si,ei); int ti=es_.indexOf(" to ");
                if(ti!=-1){
                    String ss=es_.substring(0,ti), ee=es_.substring(ti+4);
                    int sci=ss.indexOf(':'); uint8_t sh=ss.substring(0,sci).toInt(), sm=ss.substring(sci+1,ss.length()-2).toInt();
                    int eci=ee.indexOf(':'); uint8_t eh=ee.substring(0,eci).toInt(), em=ee.substring(eci+1,ee.length()-2).toInt();
                    String sampm=ss.substring(ss.length()-2), eampm=ee.substring(ee.length()-2);
                    examStartHour=(sampm=="AM")?(sh==12?0:sh):(sh==12?12:sh+12);
                    examEndHour  =(eampm=="AM")?(eh==12?0:eh):(eh==12?12:eh+12);
                    examStartMin=sm; examEndMin=em;
                    if(examStartHour<=23&&examStartMin<=59&&examEndHour<=23&&examEndMin<=59){
                        examEnabled=true; examStarted=false; saveExamToEEPROM(); resetToClockMode(); SerialBT.println("Exam set.");
                    }
                }
            }
        }
    }
    else if (input=="Info(on)") {
        styleModeActive=textEffectMode=specificAnimationMode=daftPunkMode=clockMode=false;
        mode=18; infoModeStartTime=millis(); infoDisplayState=0;
        infoModeNeedsUpdate=true; initialDraw=true; displayNeedsUpdate=true;
        display.displayClear(); display.getGraphicObject()->clear();
        SerialBT.println("INFO mode activated.");
    }
    else if (input.startsWith("buzzer(")) {
        int si=input.indexOf('(')+1,ei=input.indexOf(')',si);
        if(ei!=-1){
            String bs=input.substring(si,ei);
            if(bs=="on"){buzzerEnabled=true;SerialBT.println("Buzzer ON.");}
            else if(bs=="off"){buzzerEnabled=false;stopBuzzer();SerialBT.println("Buzzer OFF.");}
        }
    }
    else if (input=="settings") {
        SerialBT.println("=== SETTINGS ===");
        SerialBT.print("Brightness: "); SerialBT.println(currentGlobalBrightness);
        SerialBT.print("Speed: ");      SerialBT.println(getEffectiveSpeed());
        SerialBT.print("Clock: ");      SerialBT.println(clockOff?"OFF":"ON");
        SerialBT.print("Format: ");     SerialBT.println(use12HourFormat?"12h":"24h");
        SerialBT.print("Alarm: ");      SerialBT.println(alarmEnabled?"ON":"OFF");
        SerialBT.print("Exam: ");       SerialBT.println(examEnabled?"ON":"OFF");
        SerialBT.println("================");
    }
    else if (input=="help") {
        SerialBT.println("=== COMMANDS ===");
        SerialBT.println("⏰ TIME SET:");
        SerialBT.println("  time set HH:MM:SS");
        SerialBT.println("  date set DD/MM/YYYY");
        SerialBT.println("  datetime set DD/MM/YYYY HH:MM:SS");
        SerialBT.println("  time now / show time");
        SerialBT.println("📋 OTHER:");
        SerialBT.println("  clock on/off / clock off(HH:MM)");
        SerialBT.println("  clock 24 - 24hr format");
        SerialBT.println("  style(0-20) - animations");
        SerialBT.println("  textstyle(1-27) <text>");
        SerialBT.println("  bright(0-15) / speed(10-5000)");
        SerialBT.println("  alarm(HH:MM AM/PM) / alarmoff");
        SerialBT.println("  timer(H:M:S) / timer(off)");
        SerialBT.println("  exam(HH:MMam to HH:MMam)");
        SerialBT.println("  Info(on) / buzzer(on/off)");
        SerialBT.println("  passwordchange / logout");
        SerialBT.println("================");
    }
    else if (input=="logout"||input=="disconnect") {
        passwordEntered=false; initialConnectionDone=false;
        passwordAsked=false; passwordChangeState=PASSWORD_CHANGE_NONE;
        SerialBT.println("Logged out.");
    }
    else {
        daftPunkMode=false; specificAnimationMode=false; textEffectMode=false;
        clockMode=false; styleModeActive=true;
        safeStringCopy(newMessage, input.c_str(), sizeof(newMessage));
        newMessageAvailable=true;
        safeStringCopy(lastSavedText, input.c_str(), sizeof(lastSavedText));
        saveLastTextToEEPROM(); textSavedFlag=true;
        resetMatrix();
        SerialBT.print("Scrolling: "); SerialBT.println(input);
    }
}

// ========== SETUP ==========
void setup() {
  Serial.begin(115200);
  Wire.begin();
  EEPROM.begin(512);

  // Load all EEPROM settings
  loadAlarmFromEEPROM();
  loadExamFromEEPROM();
  loadGlobalSettingsFromEEPROM();
  loadPasswordFromEEPROM();
  loadHourFormatFromEEPROM();
  loadLastTextFromEEPROM();
  loadAllSpeedsFromEEPROM();

  // RTC
  if (!rtc.begin()) { 
    while (1) { 
      tone(BUZZER_PIN,1500,200); 
      delay(1000); 
    } 
  }
  if (rtc.lostPower()) { 
    // rtc.adjust(DateTime(F(__DATE__),F(__TIME__))); 
  }
  now = rtc.now();

  // Load clock off status
  loadClockOffStatus();
  if (clockOffUntil > 0) {
    clockOff = (clockOffUntil > (unsigned long)now.unixtime());
    if (!clockOff) { 
      clockOffUntil=0; 
      saveClockOffStatus(); 
    }
  }

  // Display init
  display.begin();
  display.setSpeed(0); 
  display.setPause(0);
  display.setTextAlignment(PA_CENTER);
  display.setIntensity(currentGlobalBrightness);
  display.displayClear();

  // Startup beeps
  if (!clockOff) { 
    for(int i=0;i<2;i++){ 
      beep(BEEP_SECOND_FREQ,100); 
      delay(200); 
    } 
  }

  // Wire graphic animation function pointers
  memset(graphicAnimations, 0, sizeof(graphicAnimations));
  graphicAnimations[2]  = graphicSpectrum1;
  graphicAnimations[3]  = graphicSpectrum2;
  graphicAnimations[4]  = graphicHearts;
  graphicAnimations[5]  = graphicFade;
  graphicAnimations[6]  = graphicScanner;
  graphicAnimations[7]  = graphicSnake;
  graphicAnimations[8]  = graphicMidline2;
  graphicAnimations[9]  = graphicHeartbeat;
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

  // Exam startup check
  if (examEnabled) {
    uint32_t currMin  = now.hour()*60 + now.minute();
    uint32_t startMin = examStartHour*60 + examStartMin;
    uint32_t endMin   = examEndHour*60   + examEndMin;
    if (endMin < startMin) { 
      endMin += 1440; 
      if (currMin < (startMin%1440)) currMin += 1440; 
    }
    if (currMin >= startMin && currMin < endMin) {
      examStarted = true;
      if (!clockOff) { 
        display.setTextAlignment(PA_CENTER); 
        display.print("Exam-ON"); 
        delay(1000); 
        display.displayClear(); 
      }
    } else if (currMin >= endMin) {
      examEnabled = examStarted = false; 
      saveExamToEEPROM();
    } else {
      examStarted = false;
      if (!clockOff) { 
        display.setTextAlignment(PA_CENTER); 
        display.print("Exam-ON"); 
        delay(1000); 
        display.displayClear(); 
      }
    }
  }

  if (alarmEnabled && !clockOff) {
    display.setTextAlignment(PA_CENTER); 
    display.print("Alarm-ON"); 
    delay(1000); 
    display.displayClear();
  }

  // Pin modes
  pinMode(BUZZER_PIN, OUTPUT);
  pinMode(MODE_SELECT_PIN, INPUT_PULLUP); 
  pinMode(SET_CONFIRM_PIN, INPUT_PULLUP);
  pinMode(INCREASE_PIN, INPUT_PULLUP);    
  pinMode(DECREASE_PIN, INPUT_PULLUP);
  pinMode(DISCARD_PIN, INPUT_PULLUP);     
  pinMode(BEEP_SWITCH_PIN, INPUT_PULLUP);
  pinMode(HOUR_FORMAT_SWITCH_PIN, INPUT_PULLUP);
  pinMode(IR_RECEIVER_PIN, INPUT);

  // IR
  IrReceiver.begin(IR_RECEIVER_PIN, ENABLE_LED_FEEDBACK);

  // Bluetooth
  SerialBT.begin("ESP32Clock");

  // Init state
  now = rtc.now();
  lastSecondBeeped = now.second();
  temperature      = (int8_t)rtc.getTemperature();
  lastTempRead     = millis();
  passwordAsked    = false; 
  passwordEntered = false;
  initialConnectionDone = false; 
  btConnected = false;
  passwordChangeState   = PASSWORD_CHANGE_NONE;
  powerCycleState       = 0; 
  buzzerIRState = true;

  Serial.println("=== ESP32 Clock Ready ===");
}

// ========== MAIN LOOP ==========
void loop() {
  updateTimeWithPreciseBeep();
  updateBuzzer();
  handleButtons();
  handleBluetooth();
  handleIRRemote();
  checkClockOffTimeout();

  if (!initialConnectionDone && SerialBT.hasClient() && !passwordAsked)
    askForPassword();

  // Process pending single digit on timeout
  if (bufferIndex > 0 && millisDiff(millis(), lastDigitTime) > DIGIT_TIMEOUT)
    processDigitBuffer();

  // Non-blocking error display clear
  if (errorDisplayActive && millisDiff(millis(), errorDisplayStart) > 1500) {
    errorDisplayActive = false;
    displayNeedsUpdate = true;
    updateTextDisplay();
  }

  // LCD scrolling (textstyle 27)
  if (styleModeActive && textEffectMode && currentTextStyle == 27) {
    lcdScrollSpeed = constrain(getEffectiveSpeed(), 10, 5000);
    if (millisDiff(millis(), lastLCDScroll) >= lcdScrollSpeed) {
      lastLCDScroll = millis();
      lcdScrollPosition++;
      int textWidth = strlen(newMessage) * 7;
      if ((int)lcdScrollPosition > textWidth + (int)TOTAL_COLS) lcdScrollPosition = 0;
      drawLCDScrollingText(newMessage, lcdScrollPosition);
    }
  }

  // Periodic alarm/timer/exam checks
  static unsigned long lastUpdate = 0;
  if (millisDiff(millis(), lastUpdate) >= 50) {
    lastUpdate = millis();
    if (!styleModeActive && !clockOff) {
      checkAlarm();
      if (mode == 9 || (mode == 0 && stopwatchRunning)) updateStopwatch();
      checkExamEvents();
      updateExamAlert();
      handleTimeOverTimeout();
    }
  }

  // RPT mode button handling
  static unsigned long lastRPTCheck = 0;
  if (millisDiff(millis(), lastRPTCheck) > 100) {
    lastRPTCheck = millis();
    if (rptModeActive && digitalRead(SET_CONFIRM_PIN) == LOW) {
      delay(50); 
      while (digitalRead(SET_CONFIRM_PIN) == LOW);
      activateRPTTextStyle(); 
      beep(BEEP_BUTTON_FREQ, 30);
    }
    if (rptModeActive && digitalRead(DISCARD_PIN) == LOW) {
      delay(50); 
      while (digitalRead(DISCARD_PIN) == LOW);
      rptModeActive = false; 
      resetToClockMode(); 
      beep(BEEP_BUTTON_FREQ, 100);
    }
  }

  // ===== DISPLAY ROUTING =====
  if (clockOff) {
    clearDisplayCompletely();
  }
  else if (styleModeActive) {
    if      (clockMode)                                   runClockMode();
    else if (textEffectMode && currentTextStyle == 27)    { /* handled above */ }
    else if (textEffectMode && currentTextStyle == 26)    {
      if (newMessageAvailable) {
        display.displayClear(); 
        display.getGraphicObject()->clear();
        drawLCDStaticText(newMessage); 
        newMessageAvailable = false;
      }
    }
    else if (textEffectMode)      runTextEffect();
    else if (specificAnimationMode) runSpecificAnimation();
    else if (daftPunkMode)          runDaftPunkAnimations();
    else                            scrollText();
  }
  else if (mode == 0) {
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
  else if (mode == 9)  { /* updateStopwatch() draws */ }
  else if (mode == 10 || mode == 11) { 
    updateTimeOverDisplay(); 
    display.displayAnimate(); 
  }
  else if (mode == 18) updateInfoModeDisplay();
  else if (mode == 19) {
    if (initialDraw) {
      display.displayClear(); 
      display.getGraphicObject()->clear();
      display.displayText(curMessage, PA_CENTER, effectSpeed, 0, PA_SCROLL_LEFT, PA_SCROLL_LEFT);
      initialDraw = false;
    }
    if (display.displayAnimate()) display.displayReset();
  }
  else {
    if (displayNeedsUpdate || initialDraw) updateTextDisplay();
    display.displayAnimate();
  }

  delay(10);
}
