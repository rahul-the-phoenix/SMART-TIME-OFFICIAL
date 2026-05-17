

<div align="center">

# ⏰ SMART TIME — ESP32 LED Matrix Clock & Display System

[![License: GPL v3](https://img.shields.io/badge/License-GPLv3-blue.svg)](https://www.gnu.org/licenses/gpl-3.0)
[![Platform](https://img.shields.io/badge/Platform-ESP32-green.svg)](https://www.espressif.com/)
[![Arduino](https://img.shields.io/badge/Arduino-Compatible-00979D.svg)](https://www.arduino.cc/)
[![Bluetooth](https://img.shields.io/badge/Bluetooth-Enabled-blue.svg)](https://www.espressif.com/)

*A feature-packed, multi-functional hardware console and LED matrix clock system with rich animations, persistent alarms, custom countdown timers, a specialized Exam Mode, and dual wireless (IR + Bluetooth) control.*

<img src="assets/projectview1.jpeg" width="50%" alt="Smart Time Project View" style="border-radius: 12px; box-shadow: 0 4px 12px rgba(0,0,0,0.2); margin: 20px 0;"/>

</div>

---

## ✨ Features at a Glance

### 🕐 Core Clock Features
- **Dual Format Support:** 12/24-hour display configuration with AM/PM indicator
- **High-Precision RTC:** DS3231 module with battery backup
- **Dynamic Brightness:** Automatic day/night mode transitions
- **Custom Typography:** LCD-style digital font for matrix readability

### 🎨 Advanced Display Modes
- **21+ Graphic Animations:** Hearts, Pacman, Space Invaders, Sinewaves, Eye movements, Scanners
- **27 Text Effect Styles:** Scroll, Wipe, Fade, Blinds, Dissolve
- **INFO Loop Mode:** Cycles through Date, Time, Day, Temperature

### ⏰ Intelligent Alarm System
- **EEPROM Persistence:** Alarms saved to non-volatile memory
- **"Skip Today" Function:** Bypass single alarm without deletion
- **Acoustic Guard:** Piezo buzzer with night mode quiet windows

### ⏱️ Custom Timer & Stopwatch
- **Precision Countdowns:** Set hours, minutes, seconds
- **Live Updates & Audio Alerts**

### 📚 Specialized Exam Mode
- **Exam Schedule Tracking:** Set start/end times
- **Automated Prompts:** Alerts at 60, 30, 15, 5, and 1 minute
- **Status Updates:** Displays "START" and "TIME UP"

### 🎮 Interface & Dual Wireless Control
- **IR Remote Control:** NEC protocol (Address: `0x80`)
- **Password-Protected Bluetooth:** Secure channel (`admin123@`)

---

## 🔌 Hardware Requirements & Circuit Diagram

### Components Needed

| Component | Specification | Quantity |
| :--- | :--- | :--- |
| Microcontroller | ESP32 Development Board | 1 |
| LED Matrix Display | 6x FC-16 Modules (MAX7219) | 6 |
| RTC Module | DS3231 I2C Module | 1 |
| IR Receiver | VS1838B (NEC Protocol) | 1 |
| Tactile Switches | 6x6mm Push Button | 5 |
| SPDT Switches | Toggle Switch | 2 |
| Passive Buzzer | 5V Piezo Element | 1 |
| Resistors | 10kΩ, 220Ω | As needed |
| Connecting Wires | Jumper Wires (M-F, M-M) | As needed |
| Breadboard | 840 points | 1 |

### Circuit Diagram

<div align="center">
  <img src="assets/circuitdiagram.jpeg" width="55%" alt="Circuit Diagram" style="border-radius: 10px; box-shadow: 0 2px 8px rgba(0,0,0,0.15); margin: 20px 0;"/>
</div>

### Pin Connection Table

```
┌───────────────────────┐             ┌───────────────────────┐
│      ESP32 PIN        │             │   CONNECTED MODULE    │
├───────────────────────┼─────────────┼───────────────────────┤
│        GPIO 18        │ ──────────> │      CLK (MAX7219)    │
│        GPIO 23        │ ──────────> │     DATA (MAX7219)    │
│        GPIO 5         │ ──────────> │       CS (MAX7219)    │
│        GPIO 4         │ <────────── │     IR Receiver       │
│        GPIO 19        │ ──────────> │    Piezo Buzzer       │
│        GPIO 32        │ <────────── │     Mode Select       │
│        GPIO 33        │ <────────── │     Set / Confirm     │
│        GPIO 25        │ <────────── │     Increase (+)      │
│        GPIO 26        │ <────────── │     Decrease (-)      │
│        GPIO 27        │ <────────── │     Discard / Cancel  │
│        GPIO 14        │ <────────── │  Buzzer Enable Switch │
│        GPIO 12        │ <────────── │ 12/24hr Toggle Switch │
└───────────────────────┘             └───────────────────────┘
```

**Note:** All buttons should be connected with 10kΩ pull-down resistors. VCC (3.3V/5V) and GND connections are assumed as per module specifications.

---

## 📦 Firmware & Environment Setup

### Library Dependencies
- `MD_Parola` & `MD_MAX72xx` (MajicDesigns)
- `RTClib` (Adafruit)
- `IRremote` (ArminJo)
- `BluetoothSerial` (ESP32 built-in)

### Flashing Parameters
- **Board Target:** `ESP32 Dev Module`
- **Upload Speed:** `921600 baud`
- **Flash Size:** `4MB (32Mb)`
- **Partition Scheme:** `Default 4MB with SPIFFS`

---

## 💬 Bluetooth Control Terminal

Pair with **`ESP32Clock`** using any Serial Terminal app.

| Command | Purpose |
| :--- | :--- |
| `clock on/off` | Toggle display |
| `clock 24` | Switch to 24-hour format |
| `style(0-20)` | Render graphic animation |
| `textstyle(1-27) <msg>` | Display custom text |
| `bright(0-15)` | Adjust brightness |
| `speed(10-5000)` | Adjust animation speed |
| `alarm(HH:MM AM/PM)` | Set new alarm |
| `timer(H:M:S)` | Start countdown |
| `exam(HH:MMam to HH:MMam)`| Configure Exam Mode |
| `settings` | Show configurations |
| `logout` | End session |

---

## 💾 EEPROM Memory Map

```
0x00 ───┬────────────────────────┐
        │ Alarm Settings (0-3)   │
0x04 ───┼────────────────────────┤
        │ Magic Verification Byte│
0x0A ───┼────────────────────────┤
        │ Exam Time Arrays       │
0x14 ───┼────────────────────────┤
        │ Today-Skip Registers   │
0x1E ───┼────────────────────────┤
        │ Brightness & Core Flags│
0x64 ───┼────────────────────────┤
        │ Password Buffers       │
0xC8 ───┼────────────────────────┤
        │ Last Rendered String   │
0x100 ──┴────────────────────────┘
```

---

## 📸 Display Output Samples

<div align="center">
  <table border="0" width="85%">
    <tr>
      <td align="center" width="33%">
        <img src="assets/sampleoutput1.jpeg" width="95%" alt="Sample Output 1" style="border-radius: 8px; box-shadow: 0 2px 6px rgba(0,0,0,0.15);"/>
      </td>
      <td align="center" width="33%">
        <img src="assets/sampleoutput2.jpeg" width="95%" alt="Sample Output 2" style="border-radius: 8px; box-shadow: 0 2px 6px rgba(0,0,0,0.15);"/>
      </td>
      <td align="center" width="33%">
        <img src="assets/sampleoutput3.jpeg" width="95%" alt="Sample Output 3" style="border-radius: 8px; box-shadow: 0 2px 6px rgba(0,0,0,0.15);"/>
      </td>
    </tr>
    <tr>
      <td align="center" width="33%">
        <img src="assets/sampleoutput4.jpeg" width="95%" alt="Sample Output 4" style="border-radius: 8px; box-shadow: 0 2px 6px rgba(0,0,0,0.15);"/>
      </td>
      <td align="center" width="33%">
        <img src="assets/timeoutputsample.jpeg" width="95%" alt="Time Output Sample" style="border-radius: 8px; box-shadow: 0 2px 6px rgba(0,0,0,0.15);"/>
      </td>
      <td align="center" width="33%">
        <img src="assets/sampleoutput6.jpeg" width="95%" alt="Time Output Sample" style="border-radius: 8px; box-shadow: 0 2px 6px rgba(0,0,0,0.15);"/>
      </td>
    </tr>
   </table>
</div>

---

## 🤝 Contributing

1. Fork the Repository
2. Create Feature Branch (`git checkout -b feature/AmazingFeature`)
3. Commit Changes (`git commit -m 'Add feature'`)
4. Push to Branch (`git push origin feature/AmazingFeature`)
5. Open a Pull Request

---

## 📝 License & Contact

Distributed under **GNU General Public License v3.0**.

**Project Lead:** Rahul Manna (rahul-the-phoenix)  
- **GitHub:** [@rahul-the-phoenix](https://github.com/rahul-the-phoenix)  
- **Repository:** [https://github.com/rahul-the-phoenix/SMART-TIME](https://github.com/rahul-the-phoenix/SMART-TIME)

---

<div align="center">

**Made with ❤️ by RAHUL THE PHOENIX**

*If you find this repository helpful, don't forget to drop a ⭐!*

</div>

