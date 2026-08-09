#pragma once
#include <Arduino.h>
#include <BluetoothSerial.h>
#include "Config.h"
#include "SettingsStore.h"
#include "BuzzerManager.h"

// Owns password verification and the multi-step "change password" flow
// over Bluetooth.
class PasswordManager {
public:
  void begin(SettingsStore* store, BuzzerManager* buzzer) {
    _store = store; _buzzer = buzzer;
    if (!_store->loadPassword(_storedPassword, sizeof(_storedPassword))) {
      safeStringCopy(_storedPassword, DEFAULT_PASSWORD, sizeof(_storedPassword));
      _store->savePassword(_storedPassword);
    }
  }

  bool isUnlocked() const { return _unlocked; }
  void lock()   { _unlocked = false; _asked = false; _changeState = PASSWORD_CHANGE_NONE; }

  void askForPassword(BluetoothSerial &bt) {
    if (_asked || _unlocked) return;
    _asked = true;
    bt.println("\n\xF0\x9F\x94\x92 ENTER YOUR PASSWORD:");
    bt.println("Type your password and press Enter");
  }

  bool inChangeFlow() const { return _changeState != PASSWORD_CHANGE_NONE; }

  void processLogin(const String &input, BluetoothSerial &bt) {
    if (_unlocked) return;
    if (_attempts >= MAX_ATTEMPTS) {
      if (millisDiff(millis(), _lastAttempt) < COOLDOWN_MS) {
        unsigned long rem = (COOLDOWN_MS - millisDiff(millis(), _lastAttempt)) / 1000;
        bt.print("\xE2\x8F\xB0 Please wait "); bt.print(rem); bt.println("s.");
        return;
      }
      _attempts = 0;
    }
    if (input == _storedPassword) {
      _unlocked = true; _asked = false; _attempts = 0;
      bt.println("\n\xE2\x9C\x85 WELCOME SIR! \xF0\x9F\x91\x8B\xF0\x9F\x98\x8A");
      bt.println("Type 'help' to see available commands.");
      bt.println("Type 'passwordchange' to change your password.");
      if (_buzzer) { _buzzer->beep(BEEP_BT_COMMAND_FREQ, 100); }
    } else {
      _attempts++;
      _lastAttempt = millis();
      bt.println("\n\xE2\x9D\x8C WRONG PASSWORD.");
      bt.print("Attempts: "); bt.print(_attempts); bt.print("/"); bt.println(MAX_ATTEMPTS);
      if (_attempts >= MAX_ATTEMPTS) bt.println("Please wait 30 seconds before trying again.");
    }
  }

  void startChange(BluetoothSerial &bt) {
    _changeState = PASSWORD_CHANGE_VERIFYING;
    bt.println("\nPASSWORD CHANGE REQUESTED");
    bt.println("Please enter your CURRENT password to verify:");
  }

  void processChange(const String &input, BluetoothSerial &bt) {
    switch (_changeState) {
      case PASSWORD_CHANGE_VERIFYING:
        if (input == _storedPassword) {
          _attempts = 0;
          _changeState = PASSWORD_CHANGE_NEW_PASSWORD;
          bt.println("Verified! Enter NEW password (4-20 chars):");
        } else {
          _attempts++;
          if (_attempts >= MAX_ATTEMPTS) {
            bt.println("Too many failed attempts. Cancelled.");
            _changeState = PASSWORD_CHANGE_NONE;
          } else {
            bt.println("Wrong password, try again:");
          }
        }
        break;
      case PASSWORD_CHANGE_NEW_PASSWORD:
        if (input.length() >= 4 && input.length() <= MAX_PASSWORD_LENGTH) {
          safeStringCopy(_tempPassword, input.c_str(), sizeof(_tempPassword));
          _changeState = PASSWORD_CHANGE_CONFIRM;
          bt.println("Confirm new password:");
        } else {
          bt.println("Invalid length (4-20 chars). Try again:");
        }
        break;
      case PASSWORD_CHANGE_CONFIRM:
        if (input == _tempPassword) {
          safeStringCopy(_storedPassword, _tempPassword, sizeof(_storedPassword));
          _store->savePassword(_storedPassword);
          bt.println("PASSWORD CHANGED!");
          if (_buzzer) {
            _buzzer->beep(BEEP_BT_COMMAND_FREQ, 100); delay(200);
            _buzzer->beep(BEEP_BT_COMMAND_FREQ, 100); delay(200);
            _buzzer->beep(BEEP_BT_COMMAND_FREQ, 100);
          }
        } else {
          bt.println("Passwords do not match. Cancelled.");
        }
        _changeState = PASSWORD_CHANGE_NONE;
        break;
      default:
        _changeState = PASSWORD_CHANGE_NONE;
        break;
    }
  }

private:
  static const uint8_t MAX_ATTEMPTS = 3;
  static const unsigned long COOLDOWN_MS = 30000UL;

  SettingsStore* _store  = nullptr;
  BuzzerManager* _buzzer = nullptr;
  char _storedPassword[MAX_PASSWORD_LENGTH + 1] = DEFAULT_PASSWORD;
  char _tempPassword[MAX_PASSWORD_LENGTH + 1]   = "";
  uint8_t _attempts = 0;
  unsigned long _lastAttempt = 0;
  bool _unlocked = false;
  bool _asked    = false;
  PasswordChangeState _changeState = PASSWORD_CHANGE_NONE;
};
