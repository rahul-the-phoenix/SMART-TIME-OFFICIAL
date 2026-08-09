#pragma once
#include <Arduino.h>

// ================= HARDWARE PINS =================
#define IR_RECEIVER_PIN        4
#define HARDWARE_TYPE_DEFINE   MD_MAX72XX::FC16_HW
#define MAX_DEVICES            6
#define CLK_PIN                18
#define DATA_PIN               23
#define CS_PIN                 5
#define BUZZER_PIN             19

#define MODE_SELECT_PIN        32
#define SET_CONFIRM_PIN        33
#define INCREASE_PIN           25
#define DECREASE_PIN           26
#define DISCARD_PIN            27
#define BEEP_SWITCH_PIN        14
#define HOUR_FORMAT_SWITCH_PIN 12

// ================= IR NEC CODES =================
#define NEC_ADDRESS      0x80
#define IR_POWER_CMD     0x12
#define IR_MODE_CMD      0x1A
#define IR_MUTE_CMD      0x1E
#define IR_HOLD_CMD      0x01
#define IR_PREV_CMD      0x02
#define IR_NEXT_CMD      0x03
#define IR_EQ_CMD        0x04
#define IR_VOL_MINUS_CMD 0x05
#define IR_VOL_PLUS_CMD  0x06
#define IR_RPT_CMD       0x08
#define IR_USD_CMD       0x09
#define IR_0_CMD         0x07
#define IR_1_CMD         0x0A
#define IR_2_CMD         0x1B
#define IR_3_CMD         0x1F
#define IR_4_CMD         0x0C
#define IR_5_CMD         0x0D
#define IR_6_CMD         0x0E
#define IR_7_CMD         0x00
#define IR_8_CMD         0x0F
#define IR_9_CMD         0x19

// ================= BUZZER FREQUENCIES =================
#define BEEP_BUTTON_FREQ     1800
#define BEEP_ALARM_FREQ      2700
#define BEEP_STOPWATCH_FREQ  2700
#define BEEP_SECOND_FREQ     2700
#define BEEP_NIGHT_FREQ      800
#define BEEP_BT_COMMAND_FREQ 2700

// ================= BRIGHTNESS =================
#define DAY_BRIGHTNESS   3
#define NIGHT_BRIGHTNESS 0

// =========================================================================
// EEPROM MEMORY MAP  -- REWRITTEN TO FIX OVERLAP BUG (see notes.md, Bug #1)
// The original firmware placed EEPROM_LAST_TEXT at 200 (up to 99 bytes,
// i.e. bytes 200-298) while EEPROM_TEXTSTYLE_SPEEDS started at 256 (up to
// 56 bytes, i.e. 256-311). Those two ranges overlapped, so saving a long
// scrolling message silently corrupted the saved per-style animation
// speeds (and vice-versa). The map below gives every block its own,
// non-overlapping region with margin.
// =========================================================================
#define EEPROM_ALARM_HOUR       0
#define EEPROM_ALARM_MINUTE     1
#define EEPROM_ALARM_AM         2
#define EEPROM_ALARM_ENABLED    3
#define EEPROM_ALARM_MAGIC      4
#define EEPROM_ALARM_SKIP       5   // uint32_t -> bytes 5-8

#define EEPROM_EXAM_START_H     10
#define EEPROM_EXAM_START_M     11
#define EEPROM_EXAM_END_H       12
#define EEPROM_EXAM_END_M       13
#define EEPROM_EXAM_ENABLED     14
#define EEPROM_EXAM_STARTED     15
#define EEPROM_EXAM_MAGIC       16

#define EEPROM_GLOBAL_BRIGHTNESS 20
#define EEPROM_GLOBAL_SPEED      21 // uint16_t -> bytes 21-22
#define EEPROM_HOUR_FORMAT       24

#define EEPROM_CLOCK_OFF_UNTIL   30 // unsigned long -> bytes 30-33

#define EEPROM_PASSWORD          40  // 21 bytes -> 40-60
#define EEPROM_PASSWORD_MAGIC    61

#define EEPROM_LAST_TEXT         70  // up to 100 bytes -> 70-169

#define EEPROM_TEXTSTYLE_SPEEDS  200 // 28 * uint16_t -> 200-255
#define EEPROM_STYLE_SPEEDS      260 // 21 * uint16_t -> 260-301
// Next free address if more state is ever added: 310+

#define MAGIC_NUM      123
#define EXAM_MAGIC_NUM 200
#define PASSWORD_MAGIC 177

// ================= MISC =================
#define DISPLAY_CYCLE_INTERVAL 8000UL
#define MAX_PASSWORD_LENGTH     20
#define DEFAULT_PASSWORD        "admin123@"
#define DIGIT_TIMEOUT           3000UL
#define WATCHDOG_TIMEOUT_MS     5000UL

// ================= DISPLAY LAYOUT =================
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

// ================= PASSWORD CHANGE STATE =================
enum PasswordChangeState {
  PASSWORD_CHANGE_NONE,
  PASSWORD_CHANGE_VERIFYING,
  PASSWORD_CHANGE_NEW_PASSWORD,
  PASSWORD_CHANGE_CONFIRM
};

// ================= SAFE UTILITIES (free functions, used everywhere) =================
inline bool safeStringCopy(char* dest, const char* src, size_t destSize) {
  if (!dest || !src || destSize == 0) return false;
  strncpy(dest, src, destSize - 1);
  dest[destSize - 1] = '\0';
  return true;
}

inline unsigned long millisDiff(unsigned long now_, unsigned long then) {
  return (now_ >= then) ? (now_ - then) : (ULONG_MAX - then + now_);
}
