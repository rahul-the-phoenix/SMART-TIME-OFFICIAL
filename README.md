# ESP32 LED Matrix Clock - Complete Documentation

## 📋 Table of Contents
1. [Project Overview](#project-overview)
2. [Hardware Requirements](#hardware-requirements)
3. [Pin Connections](#pin-connections)
4. [Features](#features)
5. [Installation Guide](#installation-guide)
6. [Bluetooth Commands](#bluetooth-commands)
7. [IR Remote Control](#ir-remote-control)
8. [Button Controls](#button-controls)
9. [Display Modes](#display-modes)
10. [Troubleshooting](#troubleshooting)

---

## 🎯 Project Overview

This is a feature-rich **ESP32-based LED Matrix Clock** with a 6-unit FC-16 LED matrix display (48x8 pixels). It includes:
- Real-time clock with DS3231 RTC module
- Multiple display modes (clock, timer, alarm, exam mode)
- 21 graphic animations
- 27 text animation effects
- Bluetooth control with password protection
- IR remote control support
- Automatic brightness adjustment (day/night)
- Buzzer with enable/disable

---

## 🔧 Hardware Requirements

### Required Components
| Component | Quantity | Notes |
|-----------|----------|-------|
| ESP32 Development Board | 1 | Any ESP32 variant |
| FC-16 LED Matrix Module | 6 | MAX7219 based, daisy-chained |
| DS3231 RTC Module | 1 | Real-time clock |
| IR Receiver (VS1838B) | 1 | For remote control |
| Buzzer (passive) | 1 | 5V buzzer |
| Push Buttons | 5 | Tactile switches |
| Slide Switch (SPDT) | 2 | For beep and hour format |
| Resistors (10kΩ) | 5 | Pull-up for buttons |
| Capacitor (100µF) | 1 | Power filtering |
| Power Supply (5V/3A) | 1 | For ESP32 and matrix |

### Optional Components
- IR Remote (NEC protocol)
- Jumper wires
- Breadboard/PCB

---

## 🔌 Pin Connections

### LED Matrix (FC-16 - 6 units)
| Matrix Pin | ESP32 Pin |
|------------|-----------|
| CLK | GPIO 18 |
| DATA | GPIO 23 |
| CS | GPIO 5 |
| VCC | 5V |
| GND | GND |

### RTC DS3231
| RTC Pin | ESP32 Pin |
|---------|-----------|
| SDA | GPIO 21 |
| SCL | GPIO 22 |
| VCC | 3.3V |
| GND | GND |

### Buttons (All with 10kΩ pull-up to GND)
| Button | ESP32 Pin | Function |
|--------|-----------|----------|
| Mode Select | GPIO 32 | Cycle through modes |
| Set/Confirm | GPIO 33 | Confirm selection |
| Increase (+) | GPIO 25 | Increase value |
| Decrease (-) | GPIO 26 | Decrease value |
| Discard/Reset | GPIO 27 | Cancel/reset |

### Switches
| Switch | ESP32 Pin | Function |
|--------|-----------|----------|
| Beep Control | GPIO 14 | LOW = Beep ON, HIGH = OFF |
| Hour Format | GPIO 12 | LOW = 12-hour, HIGH = 24-hour |

### Other Components
| Component | ESP32 Pin |
|-----------|-----------|
| Buzzer | GPIO 19 |
| IR Receiver | GPIO 4 |

### Power Distribution
```
5V Power Supply
├── ESP32 (VIN)
├── LED Matrix (VCC)
└── IR Receiver (VCC)

3.3V from ESP32
├── DS3231 (VCC)
└── Pull-up resistors
```

---

## ✨ Features

### Core Features
- ✅ **Real-time Clock** - 12/24 hour format
- ✅ **Date Display** - DD/MM/YY format
- ✅ **Day Display** - Full day names (SUN-SAT)
- ✅ **Temperature Display** - Celsius from DS3231

### Alarm System
- ⏰ **Set alarm time** (Hour/Minute/AM-PM)
- ⏰ **Daily alarm** with skip for today
- ⏰ **Persistent storage** in EEPROM
- ⏰ **3-minute timeout** auto-stop

### Timer/Stopwatch
- ⏱️ **Countdown timer** (HH:MM:SS format)
- ⏱️ **Second-by-second beep** (switchable)
- ⏱️ **Continuous beep** on timeout
- ⏱️ **Auto-reset** after 3 minutes

### Exam Mode
- 📝 **Set exam start/end time**
- 📝 **Hourly remaining time alerts**
- 📝 **Critical alerts** (30, 15, 5, 1 minute left)
- 📝 **Final minute second-by-second beeps**
- 📝 **"START" and "TIME UP" alerts**

### Graphic Animations (21 styles)
| # | Name | Description |
|---|------|-------------|
| 0 | Text Scroll | Normal scrolling text |
| 1 | Daft Punk | Full animation sequence |
| 2 | Spectrum 1 | Sound spectrum bars |
| 3 | Spectrum 2 | Alternate spectrum |
| 4 | Hearts | Animated heart pattern |
| 5 | Fade | Fade in-out effect |
| 6 | Scanner | Scanning line |
| 7 | Snake | Snake pattern |
| 8 | Midline 2 | Expanding midline |
| 9 | Heartbeat | Pulsing heartbeat |
| 10 | Sinewave | Flowing sine wave |
| 11 | Wiper | Wiper blade effect |
| 12 | Scanning Bar | Moving bar |
| 13 | Pacman | Pacman animation |
| 14 | Bounce Ball | Bouncing ball |
| 15 | Arrow Scroll | Scrolling arrows |
| 16 | Arrow Rotate | Rotating arrows |
| 17 | Scroller Bar | Moving bar |
| 18 | Space Invader | Invader animation |
| 19 | Random | Random patterns |
| 20 | Eyes | Blinking eyes |

### Text Effects (27 styles)
| # | Effect | # | Effect |
|---|--------|---|--------|
| 1 | Normal (Static) | 15 | Mesh |
| 2 | Opening | 16 | Fade |
| 3 | Closing | 17 | Scroll Up Left |
| 4 | Scroll Left | 18 | Scroll Up Right |
| 5 | Scroll Right | 19 | Grow Up |
| 6 | Scroll Up | 20 | Grow Down |
| 7 | Scroll Down | 21 | Print (Static) |
| 8 | Wipe | 22 | Scan Vertical |
| 9 | Wipe Cursor | 23 | Ping Pong L-R |
| 10 | Opening | 24 | Ping Pong U-D |
| 11 | Opening Cursor | 25 | Sprite |
| 12 | Slice | 26 | **LCD Static** |
| 13 | Blinds | 27 | **LCD Scrolling** |
| 14 | Dissolve | - | - |

### LCD Font Features
- **Custom 6x8 pixel font** for digits, letters, and special characters
- **LCD-style display** for textstyle(26) and (27)
- **Static and scrolling** options
- **Centered text** automatically

### Bluetooth Features
- 🔐 **Password protected** (default: `admin123@`)
- 🔐 **Change password** via Bluetooth
- 🔐 **Auto-logout** on disconnect
- 📱 **Full command control**
- 📱 **Real-time feedback**

### IR Remote Features
- 🎮 **NEC protocol support** (Address: 0x80)
- 🎮 **Power cycling** (12h → 24h → OFF → ON)
- 🎮 **Direct digit input** for settings
- 🎮 **Speed and brightness control**
- 🎮 **Mute button** for buzzer

---

## 📥 Installation Guide

### 1. Install Arduino IDE (if not installed)
Download from [arduino.cc](https://www.arduino.cc/en/software)

### 2. Install ESP32 Board Support
```
File → Preferences → Additional Board Manager URLs
Add: https://raw.githubusercontent.com/espressif/arduino-esp32/gh-pages/package_esp32_index.json

Tools → Board → Board Manager → Search "ESP32" → Install
```

### 3. Install Required Libraries
```
Sketch → Include Library → Manage Libraries
Install the following:
- MD_Parola by MajicDesigns (v3.6.2+)
- MD_MAX72XX by MajicDesigns (v3.4.2+)
- RTClib by Adafruit (v2.1.0+)
- IRremote by shirriff, z3t0, ArminJo (v4.1.0+)
```

### 4. Upload Code
1. Connect ESP32 via USB
2. Select board: `Tools → Board → ESP32 Dev Module`
3. Select port: `Tools → Port → COMx (ESP32)`
4. Click Upload (→) button

### 5. First Boot
- **Initial password:** `admin123@`
- Connect via Bluetooth from phone
- Type password and press Enter
- Change password with `passwordchange` command

---

## 📱 Bluetooth Commands

### Connection Setup
1. Enable Bluetooth on phone
2. Pair with `ESP32Clock`
3. Open Serial Bluetooth Terminal app
4. Type password: `admin123@`
5. Press Enter to authenticate

### Basic Commands
| Command | Description |
|---------|-------------|
| `help` | Show all commands |
| `settings` | Display current settings |
| `logout` | Logout (re-authentication required) |
| `passwordchange` | Change password |

### Clock Control
| Command | Description |
|---------|-------------|
| `clock on` | Turn display ON |
| `clock off` | Turn display OFF (indefinite) |
| `clock off(01:30)` | OFF for 1 hour 30 minutes |
| `clock 24` | Switch to 24-hour format |
| `clock 12` | Switch to 12-hour format |

### Display Control
| Command | Description |
|---------|-------------|
| `bright(0-15)` | Set brightness (0=dim, 15=brightest) |
| `speed(10-5000)` | Set animation speed (ms) |
| `Info(on)` | Activate INFO mode |

### Animation Commands
| Command | Description |
|---------|-------------|
| `style(0)` | Text scrolling mode |
| `style(1-20)` | Graphic animations |
| `textstyle(1-27) [text]` | Text effects |
| `time(1)` | Real-time clock mode |

### Textstyle Examples
```
textstyle(26) HELLO WORLD    → LCD static text
textstyle(27) WELCOME        → LCD scrolling text
textstyle(4) MESSAGE         → Scroll left animation
textstyle(1) CENTER TEXT     → Static centered text
```

### Alarm Commands
| Command | Description |
|---------|-------------|
| `alarm(12:00 AM)` | Set alarm (12-hour format) |
| `alarmoff` | Disable alarm permanently |
| `todayalarmoff` | Skip today's alarm only |
| `alarm(off)` | Same as todayalarmoff |

### Timer Commands
| Command | Description |
|---------|-------------|
| `timer(01:30:00)` | Start 1h 30m timer |
| `timer(05:00)` | Start 5m timer (seconds optional) |
| `timer(off)` | Stop timer |
| `timer off` | Alternative stop command |

### Exam Mode Commands
| Command | Description |
|---------|-------------|
| `exam(09:00AM to 12:00PM)` | Set exam schedule |
| `exam(off)` | Disable exam mode |
| `exam off` | Alternative disable |

### Buzzer Control
| Command | Description |
|---------|-------------|
| `buzzer(on)` | Enable buzzer |
| `buzzer(off)` | Disable buzzer |

---

## 🎮 IR Remote Control

### Remote Configuration
- **Protocol:** NEC
- **Address:** 0x80
- **Receiver Pin:** GPIO 4

### Button Mapping

| Remote Button | Function |
|---------------|----------|
| **POWER** | Cycle: 12h → 24h → OFF → ON |
| **MODE** | Cycle through modes |
| **MUTE** | Toggle buzzer ON/OFF |
| **HOLD/SET** | Confirm/Enter |
| **PREV (◀)** | Decrease value / Increase speed |
| **NEXT (▶)** | Increase value / Decrease speed |
| **EQ** | Activate INFO Mode |
| **VOL-** | Decrease brightness |
| **VOL+** | Increase brightness |
| **RPT** | Cycle text styles (when in RPT mode) |
| **U/SD** | Discard/Reset |
| **0-9** | Direct digit input for settings |

### Digit Input Mode
When setting alarm/timer/exam times:
- Press digits 0-9 to enter values
- Buffer auto-processes after 2 digits
- Timeout after 8 seconds (auto-process single digit)
- Invalid values reset to 00 with error beep

### Power Cycle Sequence
1. **First press** → 12-hour format ON
2. **Second press** → 24-hour format ON  
3. **Third press** → Display OFF
4. **Fourth press** → 12-hour format ON (repeat)

---

## 🔘 Button Controls

### Physical Button Layout
```
[Mode]  [Set]  [Inc]  [Dec]  [Discard]
 GPIO32  GPIO33 GPIO25 GPIO26  GPIO27
```

### Button Functions

| Mode | Mode Button | Set Button | Inc/Dec | Discard |
|------|-------------|------------|---------|---------|
| **Clock** | Enter menu | - | - | Disable alarm |
| **Alarm Menu** | Next menu | Enter setting | - | Exit to clock |
| **Setting Mode** | - | Next field | Adjust value | Cancel |
| **Timer Menu** | Next menu | Enter setting | - | Exit |
| **Timer Running** | - | Stop timer | - | Reset |
| **Alarm Ringing** | Stop | - | - | Disable alarm |
| **Exam Menu** | Next menu | Enter setting | - | Exit |

### Long Press Functions
- **INC/DEC buttons:** Hold for 1 second → auto-repeat every 200ms
- **Beep feedback:** Short beep on press, beep on auto-repeat start

---

## 📺 Display Modes

### Mode 0: Clock Mode (Default)
```
HH:MM:SS  (12h or 24h format)
- Colon blinks every second
- Second beep (switchable)
- Automatic day/night brightness
```

### Mode 1: Alarm Menu
```
"Alarm-ON" or " Alarm "
- Press SET to configure
- Press MODE to next menu
```

### Mode 2: Timer Menu
```
"Timer"
- Press SET to configure
- Press MODE to exam menu
```

### Mode 3-5: Alarm Settings
```
3: "Hour: 12"  (1-12)
4: "Min: 00"   (0-59)
5: "AM"        (AM/PM toggle)
```

### Mode 6-8: Timer Settings
```
6: "Hour: 00"  (0-23)
7: "Min: 00"   (0-59)
8: "Sec: 00"   (0-59)
```

### Mode 9: Timer Running
```
HH:MM:SS (countdown)
- Second beep (switchable)
- Colon blinks
```

### Mode 10-11: Time Over
```
"TIME UP" (blinking)
- Continuous beep
- Auto-stop after 3 minutes
```

### Mode 13: Exam Menu
```
"Exam-ON" or " Exam "
- Press SET to configure
```

### Mode 14-17: Exam Settings
```
14: "Srt-H: 09"  (Start hour 0-23)
15: "Srt-M: 00"  (Start minute 0-59)
16: "End-H: 17"  (End hour 0-23)
17: "End-M: 00"  (End minute 0-59)
```

### Mode 18: INFO Mode
Cycles every 8 seconds:
1. **Date** - DD/MM/YY
2. **Time** - HH:MM AM/PM
3. **Day** - Full day name
4. **Temperature** - T=XX°C

---

## ⚙️ Configuration Settings

### EEPROM Memory Map
| Address | Size | Setting |
|---------|------|---------|
| 0-3 | 4 bytes | Alarm hour/minute/AM/enabled |
| 4 | 1 byte | Magic number (123) |
| 10-15 | 6 bytes | Exam settings |
| 16 | 1 byte | Exam magic (200) |
| 20-24 | 5 bytes | Alarm skip day |
| 30-31 | 2 bytes | Global brightness/speed |
| 40-44 | 5 bytes | Clock off until timestamp |
| 50 | 1 byte | Hour format (0/1) |
| 100-150 | 51 bytes | Password storage |
| 150 | 1 byte | Password magic (177) |
| 200-256 | 56 bytes | Text style speeds |
| 256-298 | 42 bytes | Graphic style speeds |

### Default Settings
- **Brightness:** Day=3, Night=0
- **Speed:** style(0)=100ms, textstyle(26/27)=0/80ms
- **Hour format:** Determined by switch (LOW=12h)
- **Beep:** Enabled (switch LOW)
- **Password:** `admin123@`

---

## 🐛 Troubleshooting

### Common Issues

#### Display not working
- Check power supply (5V/3A minimum)
- Verify connections (CLK=18, DATA=23, CS=5)
- Check MAX_DEVICES = 6 in code
- Try reducing brightness: `bright(5)`

#### RTC not keeping time
- Replace CR2032 battery
- Check I2C connections (SDA=21, SCL=22)
- Verify RTC is DS3231 (not DS1307)

#### Bluetooth connection fails
- Power cycle ESP32
- Remove pairing and re-pair
- Check password case sensitivity
- Default password: `admin123@`

#### IR remote not responding
- Check receiver pin (GPIO 4)
- Verify remote uses NEC protocol
- Test with different remote
- Check IR receiver voltage (3.3-5V)

#### Buzzer not working
- Check BEEP_SWITCH_PIN (GPIO 14) state
- Verify software enable: `buzzer(on)`
- Test with: `tone(19, 2000, 500)`

#### Display flickering
- Add 100µF capacitor across power
- Check ground connections
- Reduce brightness
- Add delay(10) in main loop (already present)

#### EEPROM not saving
- EEPROM.begin(512) in setup
- Call EEPROM.commit() after writes
- Check for valid magic numbers

### Debug Output
Enable Serial Monitor (115200 baud) to see:
- Button presses
- IR commands received
- Bluetooth authentication
- Speed changes
- Mode transitions

---

## 📊 Power Consumption

| State | Current Draw |
|-------|---------------|
| Display OFF | ~50mA |
| Display ON (brightness 0) | ~200mA |
| Display ON (brightness 3) | ~500mA |
| Display ON (brightness 15) | ~1.2A |
| All features active | ~1.5A |

**Recommendation:** Use 5V/3A power supply for reliable operation

---

## 🔄 Updates & Modifications

### Changing Default Password
```cpp
#define DEFAULT_PASSWORD "admin123@"  // Line ~190
```

### Adjusting Day/Night Times
```cpp
#define DAY_BRIGHTNESS 3   // 6:00 AM to 9:00 PM
#define NIGHT_BRIGHTNESS 0 // 9:00 PM to 6:00 AM
// Change hours in loop() brightness control section
if (currentHour >= 6 && currentHour < 21)  // Day hours
```

### Adding Custom Text
```cpp
// In setup() or via Bluetooth:
textstyle(26) YOUR MESSAGE
textstyle(27) SCROLLING TEXT
```

### Modifying Animation Speed Defaults
```cpp
uint16_t defaultStyleSpeeds[21] = {
  100,  // style(0) - Text scrolling
  300,  // style(1) - Daft Punk
  // ... modify values as needed
};
```

---

## 📝 License & Credits

### Libraries Used
- **MD_Parola/MD_MAX72XX** by MajicDesigns
- **RTClib** by Adafruit Industries
- **IRremote** by ArminJo

### Author Notes
- ESP32-based clock with extensive features
- Custom LCD-style font engine
- Password-protected Bluetooth control
- Comprehensive IR remote support

### Version History
- **v1.0** - Initial release with all features
- Supports 6-unit FC-16 matrix
- 21 graphic + 27 text animations
- DS3231 RTC with temperature

---

## 📞 Support

### Debug Commands
Open Serial Monitor (115200 baud) for real-time debugging:
```
=== SYSTEM STARTING ===
Password System: EVERY connection requires password
IR Remote initialized (NEC Protocol)
IR - Addr: 0x80, Cmd: 0x12 - POWER
```

### Common Serial Output
- `"IR: Clock ON (12-hour)"` - Power button pressed
- `"RPT mode ON"` - RPT button pressed
- `"Password authentication successful"` - BT login
- `"Style(0) speed increased to 150ms"` - Speed change

---

**Enjoy your ESP32 LED Matrix Clock! 🕒✨**
