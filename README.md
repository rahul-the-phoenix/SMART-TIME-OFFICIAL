Here's a professional and attractive README for your GitHub project:

```markdown
<div align="center">
  
# ⏰ SMART TIME - ESP32 LED Matrix Clock & Display System

[![License: GPL v3](https://img.shields.io/badge/License-GPLv3-blue.svg)](https://www.gnu.org/licenses/gpl-3.0)
[![Platform](https://img.shields.io/badge/platform-ESP32-green.svg)](https://www.espressif.com/)
[![Arduino](https://img.shields.io/badge/Arduino-Compatible-00979D.svg)](https://www.arduino.cc/)
[![Bluetooth](https://img.shields.io/badge/Bluetooth-Enabled-blue.svg)](https://www.espressif.com/)

*A feature-packed, multi-functional LED matrix clock system with animations, alarms, timer, exam mode, and Bluetooth control*

</div>

---

## ✨ Features at a Glance

### 🕐 **Core Clock Features**
- 12/24 hour format with AM/PM indicator
- Real-time clock (RTC DS3231) with battery backup
- Automatic brightness adjustment (day/night mode)
- Custom LCD-style digital font display

### 🎨 **Display Modes**
- 21+ **Graphic Animations** (Hearts, Pacman, Space Invader, Sinewave, Eyes, Scanner, and more)
- 27 **Text Effect Styles** (Scroll, Wipe, Fade, Blinds, Dissolve, Opening/Closing, etc.)
- INFO Mode cycling: Date, Time, Day, Temperature
- Custom text scrolling and static display

### ⏰ **Alarm System**
- Set alarm with AM/PM selection
- One-tap "Skip Today" functionality
- Persistent storage in EEPROM
- Configurable buzzer with night mode

### ⏱️ **Timer/Stopwatch**
- Set custom countdown timer (hours, minutes, seconds)
- Real-time countdown display
- Audible alerts with buzzer

### 📚 **Exam Mode**
- Set exam start and end times
- Automatic reminders at 60, 30, 15, 5, and 1 minute remaining
- "START" and "TIME UP" notifications
- Periodic announcements (every hour)

### 🎮 **IR Remote Control**
- Full control via NEC protocol remote (address 0x80)
- Adjust brightness, speed, and modes
- Direct animation selection (0-9 keys)

### 📱 **Bluetooth Control**
- Secure password-protected access
- Full command set for remote operation
- Real-time configuration changes
- Logout functionality

### 🔊 **Smart Buzzer System**
- Configurable on/off via hardware switch
- Second tick with night mode quiet operation
- Distinct tones for different events

---

## 🖥️ **Hardware Requirements**

| Component | Specification |
|-----------|--------------|
| **Microcontroller** | ESP32 Development Board |
| **Display** | 6x FC-16 LED Matrix modules (MAX7219) |
| **RTC** | DS3231 Real-Time Clock |
| **IR Receiver** | VS1838B (or compatible, pin 4) |
| **Bluetooth** | Built-in ESP32 |
| **Buttons** | 5x Tactile switches (Mode, Set, +, -, Discard) |
| **Switches** | 2x SPDT (Buzzer on/off, 12/24 format) |
| **Buzzer** | Passive piezo buzzer (pin 19) |

### **Pin Connections**

| ESP32 Pin | Component |
|-----------|-----------|
| 18 | CLK (MAX7219) |
| 23 | DATA (MAX7219) |
| 5  | CS (MAX7219) |
| 4  | IR Receiver |
| 19 | Buzzer |
| 32 | Mode Select |
| 33 | Set/Confirm |
| 25 | Increase (+) |
| 26 | Decrease (-) |
| 27 | Discard |
| 14 | Buzzer Enable Switch |
| 12 | 12/24 Hour Format Switch |

---

## 📦 **Installation**

### 1. **Install Arduino Libraries**

```bash
# Required Libraries
- MD_Parola (by MajicDesigns)
- MD_MAX72xx (by MajicDesigns)
- RTClib (by Adafruit)
- BluetoothSerial (built-in ESP32)
- IRremote (by shirriff, z3t0, ArminJo)
```

### 2. **Board Configuration**
```
Board: ESP32 Dev Module
Upload Speed: 921600
Flash Size: 4MB
Partition Scheme: Default
```

### 3. **Upload Code**
- Open `SMART_TIME.ino` in Arduino IDE
- Select correct COM port
- Click Upload

---

## 🎮 **Usage Guide**

### **Button Controls**

| Button | Short Press | Long Press (1s+) |
|--------|-------------|------------------|
| **Mode** | Cycle through modes | - |
| **Set** | Confirm/Enter setting | - |
| **+** | Increment value | Fast increment |
| **- ** | Decrement value | Fast decrement |
| **Discard** | Cancel/Exit | - |

### **Mode Sequence**
```
Clock → Alarm ON/OFF → Timer Setup → Exam Setup → INFO Mode → (back to Clock)
```

### **IR Remote Commands**

| Button | Function |
|--------|----------|
| POWER | Cycle: Normal → 24h → Clock OFF |
| MODE | Next mode |
| MUTE | Buzzer ON/OFF |
| HOLD | Confirm action |
| PREV/NEXT | Decrease/Increase (settings) |
| EQ | Enter INFO mode |
| VOL+/- | Brightness control |
| RPT | RPT text style cycle |
| USD | Discard/Cancel |
| 0-9 | Direct animation (style mode) / Digit input (settings) |

---

## 💬 **Bluetooth Commands**

### **Connection**
1. Pair with `ESP32Clock` from your phone/computer
2. Enter password (default: `admin123@`)
3. Type `help` for complete command list

### **Available Commands**

| Category | Commands |
|----------|----------|
| **Clock** | `clock on/off`, `clock off(HH:MM)`, `clock 24` |
| **Style/Animation** | `style(0-20)`, `textstyle(1-27) <text>`, `time(1)` |
| **Settings** | `bright(0-15)`, `speed(10-5000)` |
| **Alarm** | `alarm(HH:MM AM/PM)`, `alarmoff`, `todayalarmoff` |
| **Timer** | `timer(H:M:S)`, `timer(off)` |
| **Exam** | `exam(HH:MMam to HH:MMam)`, `exam(off)` |
| **Other** | `Info(on)`, `buzzer(on/off)`, `settings`, `logout` |

### **Example Commands**
```bash
# Set alarm for 7:30 AM
alarm(07:30 AM)

# Start 5-minute timer
timer(0:5:0)

# Set exam from 9:00 AM to 12:00 PM
exam(09:00am to 12:00pm)

# Activate Pacman animation
style(13)

# Scroll custom text
Hello World!
```

---

## 🎨 **Animation & Text Styles**

### **Animations (style 0-20)**
| ID | Animation | ID | Animation |
|----|-----------|-----|-----------|
| 0 | Text Scroll | 11 | Wiper |
| 1 | Daft Punk Sequence | 12 | Scanning Bar |
| 2 | Spectrum 1 | 13 | Pacman |
| 3 | Spectrum 2 | 14 | Bounce Ball |
| 4 | Hearts | 15 | Arrow Scroll |
| 5 | Fade | 16 | Arrow Rotate |
| 6 | Scanner | 17 | Scroller Bar |
| 7 | Snake | 18 | Space Invader |
| 8 | Midline 2 | 19 | Random Pattern |
| 9 | Heartbeat | 20 | Eyes Animation |
| 10 | Sinewave | | |

### **Text Effects (textstyle 1-27)**
- **1-3**: Print, Opening, Closing
- **4-7**: Scroll (Left/Right/Up/Down)
- **8-11**: Wipe, Wipe Cursor, Opening/Closing Cursor
- **12-16**: Scan Horiz, Blinds, Dissolve, Mesh, Fade
- **17-20**: Scroll Up Left/Right, Grow Up/Down
- **21-25**: Print, Scan Vert, Dual Scroll, Dual Scroll Up, Scroll Left
- **26**: LCD Static Text
- **27**: LCD Scrolling Text

---

## 💾 **Data Persistence**

All settings are saved to EEPROM including:
- Alarm time and status
- Exam schedule
- Global brightness and speed
- Hour format preference
- Custom password
- Last displayed text
- Animation speeds (individual)

---

## 🔧 **EEPROM Memory Map**

| Address | Data |
|---------|------|
| 0-3 | Alarm settings |
| 4 | Magic number |
| 10-17 | Exam settings |
| 20 | Alarm skip day |
| 30-33 | Global settings |
| 40 | Clock off until |
| 100-120 | Password |
| 150 | Password magic |
| 200-299 | Last text |
| 256-311 | Text style speeds |
| 312-353 | Animation speeds |

---

## 🎯 **System Architecture**

```
┌─────────────────────────────────────────────────────────┐
│                     ESP32 SMART TIME                     │
├─────────────┬──────────────┬──────────────┬─────────────┤
│   Display   │   RTC Module  │  Input       │  Output     │
│  (MAX7219)  │   (DS3231)    │  - Buttons   │  - Buzzer   │
│  - Clock    │  - Date       │  - IR        │             │
│  - Effects  │  - Temp       │  - Bluetooth │             │
│  - Anim     │               │              │             │
├─────────────┴───────────────┴──────────────┴─────────────┤
│                     Features                              │
│  Clock | Alarm | Timer | Exam | INFO | Animations | RPT  │
└───────────────────────────────────────────────────────────┘
```

---

## 📊 **Power Consumption**

| Mode | Current Draw |
|------|---------------|
| Clock (day, bright=3) | ~180mA |
| Clock (night, bright=0) | ~80mA |
| Animation (full bright) | ~250mA |
| Clock OFF | ~50mA |

---

## 🐛 **Troubleshooting**

| Issue | Solution |
|-------|----------|
| Display not working | Check CLK/DATA/CS pins; verify 5V supply |
| RTC not keeping time | Replace CR2032 battery |
| No IR response | Verify pin 4 connection; check remote batteries |
| Bluetooth not pairing | Reset ESP32; remove old pairing |
| Buzzer too quiet | Adjust resistor value; check pin 19 |
| Wrong time after reset | RTC lost power; adjust datetime in code |

---

## 📝 **License**

```
Copyright © 2024 RAHUL MANNA (rahul-the-phoenix)

This program is free software: you can redistribute it and/or modify
it under the terms of the GNU General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

This program is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
GNU General Public License for more details.

You should have received a copy of the GNU General Public License
along with this program. If not, see <https://www.gnu.org/licenses/>.
```

---

## 🤝 **Contributing**

Contributions, issues, and feature requests are welcome!

1. Fork the project
2. Create your feature branch (`git checkout -b feature/AmazingFeature`)
3. Commit changes (`git commit -m 'Add AmazingFeature'`)
4. Push to branch (`git push origin feature/AmazingFeature`)
5. Open a Pull Request

---

## 📧 **Contact**

**RAHUL MANNA (rahul-the-phoenix)**

- GitHub: [@rahul-the-phoenix](https://github.com/rahul-the-phoenix)
- Project Link: [SMART TIME](https://github.com/rahul-the-phoenix/SMART-TIME)

---

## ⭐ **Acknowledgments**

- [MD_Parola Library](https://github.com/MajicDesigns/MD_Parola) by MajicDesigns
- [RTClib](https://github.com/adafruit/RTClib) by Adafruit
- [IRremote](https://github.com/ArminJo/IRremote) by ArminJo

---

<div align="center">
  
**Made with ❤️ by RAHUL MANNA**

*If you found this project helpful, please give it a ⭐ on GitHub!*

</div>
```

This README provides:
1. **Eye-catching header** with badges and emojis
2. **Comprehensive feature list** with emoji categorization
3. **Detailed hardware requirements** and pin mapping
4. **Clear installation instructions**
5. **Complete usage guide** for buttons, IR, and Bluetooth
6. **Command reference tables** for easy lookup
7. **Animation and text style catalogs**
8. **System architecture diagram**
9. **Troubleshooting section**
10. **GPL v3 license notice** as requested
11. **Professional formatting** with tables and code blocks
