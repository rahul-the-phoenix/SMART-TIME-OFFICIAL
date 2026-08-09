#pragma once
#include <BluetoothSerial.h>
#include "Config.h"
#include "ClockController.h"
#include "PasswordManager.h"

// Owns the BluetoothSerial link, login/password-change gating, and every
// text command (clock on/off, style(), textstyle(), alarm(), timer(),
// exam(), bright(), speed(), buzzer(), settime(), setdate(), setcurrent(),
// settings, help, logout, or a plain scrolling message).
class BluetoothController {
public:
  PasswordManager password;

  void begin(ClockController* clock, const char* deviceName) {
    _clock = clock;
    password.begin(&clock->settings, &clock->buzzer);
    _bt.begin(deviceName);
  }

  void update() {
    bool isConnected = _bt.hasClient();
    if (isConnected && !_wasConnected) {
      _btConnected = true; password.lock();
      _initialConnectionDone = false;
      password.askForPassword(_bt);
    }
    if (!isConnected && _wasConnected) {
      _btConnected = false; password.lock(); _initialConnectionDone = false;
    }
    _wasConnected = isConnected;

    if (!_initialConnectionDone && isConnected)
      password.askForPassword(_bt); // no-op if already asked/unlocked

    if (!_bt.available()) return;

    String input = _bt.readStringUntil('\n');
    input.trim();
    _clock->buzzer.beep(BEEP_BT_COMMAND_FREQ, 100);
    auto &st = _clock->state;

    // Any real command (other than staying "clock off") cancels clock-off.
    if (st.clockOff && input != "clock off" && !input.startsWith("clock off(")) {
      st.clockOff = false; st.clockOffUntil = 0; _clock->saveClockOffUntil();
      if (password.isUnlocked()) _bt.println("Clock turned ON.");
    }

    if (password.inChangeFlow()) { password.processChange(input, _bt); return; }
    if (!password.isUnlocked())  { password.processLogin(input, _bt); if (password.isUnlocked()) _initialConnectionDone = true; return; }
    if (input == "passwordchange") { password.startChange(_bt); return; }

    const char* command = input.c_str();
    if (strncmp(command,"style(",6)==0 || strncmp(command,"textstyle(",10)==0 || strncmp(command,"time(",5)==0) {
      processStyleCommand(command);
      if (strncmp(command,"textstyle(",10)==0) {
        const char* ts = strchr(command, ')');
        if (ts) {
          ts++;
          safeStringCopy(st.lastSavedText, ts, sizeof(st.lastSavedText));
          int len = strlen(st.lastSavedText);
          while (len>0 && (st.lastSavedText[len-1]==' '||st.lastSavedText[len-1]=='\n'||st.lastSavedText[len-1]=='\r'))
            st.lastSavedText[--len]='\0';
          _clock->settings.saveLastText(st.lastSavedText);
        }
      }
      return;
    }

    handleTextCommand(input);
  }

private:
  BluetoothSerial _bt;
  ClockController* _clock = nullptr;
  bool _wasConnected = false;
  bool _btConnected = false;
  bool _initialConnectionDone = false;

  void processStyleCommand(const char* command) {
    auto &st = _clock->state;
    auto &an = _clock->animation;
    _clock->buzzer.beep(BEEP_BT_COMMAND_FREQ, 100);

    auto activateSpecific = [&](uint8_t num, const char* name) {
      st.daftPunkMode=false; st.specificAnimationMode=true; st.textEffectMode=false; st.clockMode=false;
      st.styleModeActive=true; st.specificAnimation=num; _clock->setRestartAnim(true);
      _clock->animation.resetMatrix(); an.globalSpeed=0;
      Serial.print(name); Serial.println(" activated.");
      if (password.isUnlocked()) { _bt.print(name); _bt.println(" activated."); }
    };

    if (strcmp(command,"style(0)")==0) {
      st.daftPunkMode=false; st.specificAnimationMode=false; st.textEffectMode=false;
      st.clockMode=false; st.styleModeActive=true; an.resetMatrix();
      if (password.isUnlocked()) _bt.println("Text scroll mode activated.");
    }
    else if (strcmp(command,"style(1)")==0) {
      st.daftPunkMode=true; st.specificAnimationMode=false; st.textEffectMode=false;
      st.clockMode=false; st.styleModeActive=true; an.resetMatrix(); an.resetDaftPunk();
      if (password.isUnlocked()) _bt.println("Daft Punk sequence activated.");
    }
    else if (strcmp(command,"style(2)")==0)  activateSpecific(2,  "Sound Spectrum 1");
    else if (strcmp(command,"style(3)")==0)  activateSpecific(3,  "Sound Spectrum 2");
    else if (strcmp(command,"style(4)")==0)  activateSpecific(4,  "Hearts");
    else if (strcmp(command,"style(5)")==0)  activateSpecific(5,  "Fade");
    else if (strcmp(command,"style(6)")==0)  activateSpecific(6,  "Scanner");
    else if (strcmp(command,"style(7)")==0)  activateSpecific(7,  "Snake");
    else if (strcmp(command,"style(8)")==0)  activateSpecific(8,  "Midline 2");
    else if (strcmp(command,"style(9)")==0)  activateSpecific(9,  "Heartbeat");
    else if (strcmp(command,"style(10)")==0) activateSpecific(10, "Sinewave");
    else if (strcmp(command,"style(11)")==0) activateSpecific(11, "Wiper");
    else if (strcmp(command,"style(12)")==0) activateSpecific(12, "Scanning Bar");
    else if (strcmp(command,"style(13)")==0) activateSpecific(13, "Pacman");
    else if (strcmp(command,"style(14)")==0) activateSpecific(14, "Bounce Ball");
    else if (strcmp(command,"style(15)")==0) activateSpecific(15, "Arrow Scroll");
    else if (strcmp(command,"style(16)")==0) activateSpecific(16, "Arrow Rotate");
    else if (strcmp(command,"style(17)")==0) activateSpecific(17, "Scroller Bar");
    else if (strcmp(command,"style(18)")==0) activateSpecific(18, "Space Invader");
    else if (strcmp(command,"style(19)")==0) activateSpecific(19, "Random Pattern");
    else if (strcmp(command,"style(20)")==0) activateSpecific(20, "Eyes Animation");
    else if (strncmp(command,"textstyle(",10)==0) {
      int style = atoi(command + 10);
      if (style >= 1 && style <= 27) {
        st.daftPunkMode=false; st.specificAnimationMode=false; st.textEffectMode=true;
        st.clockMode=false; st.styleModeActive=true; st.currentTextStyle=style;
        st.lcdStaticMode = (style == 26);
        const char* textStart = strchr(command, ')');
        if (textStart) {
          textStart++;
          safeStringCopy(st.newMessage, textStart, sizeof(st.newMessage));
          int len = strlen(st.newMessage);
          while (len>0 && (st.newMessage[len-1]==' '||st.newMessage[len-1]=='\n'||st.newMessage[len-1]=='\r')) st.newMessage[--len]='\0';
          if (style==27 && len>0 && st.newMessage[len-1]!='+' && len < (int)sizeof(st.newMessage)-1) { st.newMessage[len]='+'; st.newMessage[len+1]='\0'; }
        } else {
          safeStringCopy(st.newMessage, style==27 ? "TEXT+" : "TEXT", sizeof(st.newMessage));
        }
        st.newMessageAvailable = true;
        _clock->display.clear(); _clock->display.graphic()->clear(); _clock->display.reset();
        if (password.isUnlocked()) { _bt.print("textstyle("); _bt.print(style); _bt.print(") "); _bt.println(st.newMessage); }
      }
    }
    else if (strcmp(command,"time(1)")==0) {
      st.daftPunkMode=false; st.specificAnimationMode=false; st.textEffectMode=false;
      st.clockMode=true; st.styleModeActive=true; an.resetMatrix();
      if (password.isUnlocked()) _bt.println("Real time clock mode activated.");
    }
  }

  void handleTextCommand(const String &input) {
    auto &st = _clock->state;
    auto &alarm = _clock->alarm;
    auto &exam  = _clock->exam;
    auto &sw    = _clock->stopwatch;

    if (input=="clock 24" || input=="clock24") {
      st.use12HourFormat=false; _clock->settings.saveHourFormat(false);
      st.initialDraw=true; st.displayNeedsUpdate=true;
      _clock->now = _clock->rtc.now();
      _bt.print("24-hour format. Time: ");
      _bt.print(_clock->now.hour()); _bt.print(":");
      if (_clock->now.minute()<10) _bt.print("0"); _bt.print(_clock->now.minute()); _bt.print(":");
      if (_clock->now.second()<10) _bt.print("0"); _bt.println(_clock->now.second());
    }
    // ── settime(HH:MM:SS) — set the clock time only, date stays the same ──
    else if (input.startsWith("settime(")) {
      int si=input.indexOf('(')+1, ei=input.indexOf(')',si);
      if (ei!=-1) {
        String ts=input.substring(si,ei);
        int c1=ts.indexOf(':'), c2=ts.indexOf(':',c1+1);
        if (c1!=-1 && c2!=-1) {
          uint8_t h=ts.substring(0,c1).toInt();
          uint8_t m=ts.substring(c1+1,c2).toInt();
          uint8_t s=ts.substring(c2+1).toInt();
          if (h<=23 && m<=59 && s<=59) {
            DateTime cur = _clock->rtc.now();
            _clock->rtc.adjust(DateTime(cur.year(), cur.month(), cur.day(), h, m, s));
            _clock->now = _clock->rtc.now();
            st.initialDraw = true; st.displayNeedsUpdate = true;
            _bt.print("Time set to ");
            _bt.print(h); _bt.print(":");
            if (m<10) _bt.print("0"); _bt.print(m); _bt.print(":");
            if (s<10) _bt.print("0"); _bt.println(s);
          } else {
            _bt.println("Invalid time. Use settime(HH:MM:SS), 24-hour format.");
          }
        }
      }
    }
    // ── setdate(DD/MM/YYYY) — set the calendar date only, time stays the same ──
    else if (input.startsWith("setdate(")) {
      int si=input.indexOf('(')+1, ei=input.indexOf(')',si);
      if (ei!=-1) {
        String ds=input.substring(si,ei);
        int c1=ds.indexOf('/'), c2=ds.indexOf('/',c1+1);
        if (c1!=-1 && c2!=-1) {
          uint8_t d=ds.substring(0,c1).toInt();
          uint8_t mo=ds.substring(c1+1,c2).toInt();
          uint16_t y=ds.substring(c2+1).toInt();
          if (d>=1 && d<=31 && mo>=1 && mo<=12 && y>=2000 && y<=2099) {
            DateTime cur = _clock->rtc.now();
            _clock->rtc.adjust(DateTime(y, mo, d, cur.hour(), cur.minute(), cur.second()));
            _clock->now = _clock->rtc.now();
            st.initialDraw = true; st.displayNeedsUpdate = true;
            _bt.print("Date set to ");
            _bt.print(d); _bt.print("/"); _bt.print(mo); _bt.print("/"); _bt.println(y);
          } else {
            _bt.println("Invalid date. Use setdate(DD/MM/YYYY).");
          }
        }
      }
    }
    // ── setcurrent(DD/MM/YYYY HH:MM:SS) — set date AND time together, one shot ──
    else if (input.startsWith("setcurrent(")) {
      int si=input.indexOf('(')+1, ei=input.indexOf(')',si);
      if (ei!=-1) {
        String all = input.substring(si, ei);
        all.trim();
        int spaceIdx = all.indexOf(' ');
        if (spaceIdx != -1) {
          String ds = all.substring(0, spaceIdx);
          String ts = all.substring(spaceIdx + 1);
          ts.trim();

          int dc1 = ds.indexOf('/'), dc2 = ds.indexOf('/', dc1 + 1);
          int tc1 = ts.indexOf(':'), tc2 = ts.indexOf(':', tc1 + 1);

          if (dc1 != -1 && dc2 != -1 && tc1 != -1 && tc2 != -1) {
            uint8_t d  = ds.substring(0, dc1).toInt();
            uint8_t mo = ds.substring(dc1 + 1, dc2).toInt();
            uint16_t y = ds.substring(dc2 + 1).toInt();
            uint8_t h  = ts.substring(0, tc1).toInt();
            uint8_t m  = ts.substring(tc1 + 1, tc2).toInt();
            uint8_t s  = ts.substring(tc2 + 1).toInt();

            bool validDate = (d>=1 && d<=31 && mo>=1 && mo<=12 && y>=2000 && y<=2099);
            bool validTime = (h<=23 && m<=59 && s<=59);

            if (validDate && validTime) {
              _clock->rtc.adjust(DateTime(y, mo, d, h, m, s)); // date + time set atomically
              _clock->now = _clock->rtc.now();
              st.initialDraw = true; st.displayNeedsUpdate = true;
              _bt.print("Current date & time set to ");
              _bt.print(d); _bt.print("/"); _bt.print(mo); _bt.print("/"); _bt.print(y);
              _bt.print(" ");
              _bt.print(h); _bt.print(":");
              if (m<10) _bt.print("0"); _bt.print(m); _bt.print(":");
              if (s<10) _bt.print("0"); _bt.println(s);
            } else {
              _bt.println("Invalid date/time. Use setcurrent(DD/MM/YYYY HH:MM:SS).");
            }
          } else {
            _bt.println("Invalid format. Use setcurrent(DD/MM/YYYY HH:MM:SS).");
          }
        } else {
          _bt.println("Missing time. Use setcurrent(DD/MM/YYYY HH:MM:SS).");
        }
      }
    }
    else if (input=="clock off") {
      st.clockOff=true; st.clockOffUntil=0; _clock->saveClockOffUntil(); _clock->display.clearAll();
      _bt.println("Clock OFF.");
    }
    else if (input.startsWith("clock off(")) {
      int si=input.indexOf('(')+1, ei=input.indexOf(')',si);
      if (ei!=-1) {
        String ds=input.substring(si,ei); int ci=ds.indexOf(':');
        if (ci!=-1) {
          uint8_t h=ds.substring(0,ci).toInt(), m=ds.substring(ci+1).toInt();
          if (h<=23 && m<=59) {
            st.clockOffUntil = (unsigned long)_clock->now.unixtime() + (h*3600UL) + (m*60UL);
            st.clockOff = true; _clock->saveClockOffUntil(); _clock->display.clearAll();
            _bt.print("Clock OFF for "); _bt.print(h); _bt.print("h "); _bt.print(m); _bt.println("m.");
          }
        }
      }
    }
    else if (input=="clock on") {
      st.clockOff=false; st.clockOffUntil=0; st.use12HourFormat=true;
      _clock->settings.saveHourFormat(true); _clock->saveClockOffUntil(); _clock->resetToClockMode();
      _bt.println("Clock ON.");
    }
    else if (input.startsWith("bright(")) {
      int si=input.indexOf('(')+1, ei=input.indexOf(')',si);
      if (ei!=-1) {
        uint8_t b=input.substring(si,ei).toInt();
        if (b<=15) { st.currentGlobalBrightness=b; _clock->display.setIntensity(b);
                     _clock->settings.saveGlobalSettings(b, _clock->animation.globalSpeed);
                     _bt.print("Brightness: "); _bt.println(b); }
      }
    }
    else if (input.startsWith("speed(")) {
      int si=input.indexOf('(')+1, ei=input.indexOf(')',si);
      if (ei!=-1) {
        uint16_t s=input.substring(si,ei).toInt();
        if (s>=10 && s<=5000) {
          _clock->animation.globalSpeed=s; _clock->animation.speedChanged=true; _clock->animation.lastSpeedChange=millis();
          _clock->settings.saveGlobalSettings(st.currentGlobalBrightness, s);
          _bt.print("Speed: "); _bt.print(s); _bt.println("ms");
        }
      }
    }
    else if (input=="timer off") { _clock->resetToClockMode(); _bt.println("Timer off."); }
    else if (input=="exam off" || input=="exam(off)") { exam.disable(); _clock->resetToClockMode(); _bt.println("Exam off."); }
    else if (input.startsWith("alarm(")) {
      if (input=="alarm(off)") {
        alarm.skipToday(_clock->now);
        if (alarm.ringing) alarm.stop();
        _clock->resetToClockMode();
        _bt.println("Today alarm skipped.");
      } else {
        int si=input.indexOf('(')+1, ei=input.indexOf(')',si);
        if (ei!=-1) {
          String as=input.substring(si,ei); int ci=as.indexOf(':'); int spi=as.indexOf(' ',ci+3);
          if (ci!=-1 && spi!=-1) {
            uint8_t h=as.substring(0,ci).toInt(), m=as.substring(ci+1,spi).toInt();
            bool am = (as.substring(spi+1)=="AM");
            if (h>=1 && h<=12 && m<=59) {
              alarm.hour12=h; alarm.minute=m; alarm.am=am; alarm.enabled=true; alarm.save();
              _clock->resetToClockMode(); _bt.println("Alarm set.");
            }
          }
        }
      }
    }
    else if (input=="alarmoff") {
      alarm.disableAndStop(); _clock->resetToClockMode(); _bt.println("Alarm off.");
    }
    else if (input=="todayalarmoff") {
      alarm.skipToday(_clock->now);
      if (alarm.ringing) alarm.stop();
      _clock->resetToClockMode(); _bt.println("Today alarm skipped.");
    }
    else if (input.startsWith("timer(")) {
      if (input=="timer(off)") { sw.stopAndReset(); _clock->resetToClockMode(); _bt.println("Timer off."); }
      else {
        int si=input.indexOf('(')+1, ei=input.indexOf(')',si);
        if (ei!=-1) {
          String ts=input.substring(si,ei); int fc=ts.indexOf(':'), sc=ts.indexOf(':',fc+1);
          if (fc!=-1) {
            uint8_t h=ts.substring(0,fc).toInt();
            uint8_t m=(sc!=-1)?ts.substring(fc+1,sc).toInt():ts.substring(fc+1).toInt();
            uint8_t s=(sc!=-1)?ts.substring(sc+1).toInt():0;
            sw.setDuration(h,m,s);
            if (sw.start()) {
              st.mode=9; st.initialDraw=true; st.displayNeedsUpdate=true;
              _clock->display.clear(); _clock->display.graphic()->clear();
              _bt.println("Timer started.");
            }
          }
        }
      }
    }
    else if (input.startsWith("exam(")) {
      if (input=="exam(off)") { exam.disable(); _clock->resetToClockMode(); _bt.println("Exam off."); }
      else {
        int si=input.indexOf('(')+1, ei=input.indexOf(')',si);
        if (ei!=-1) {
          String es_=input.substring(si,ei); int ti=es_.indexOf(" to ");
          if (ti!=-1) {
            String ss=es_.substring(0,ti), ee=es_.substring(ti+4);
            int sci=ss.indexOf(':'); uint8_t sh=ss.substring(0,sci).toInt(), sm=ss.substring(sci+1,ss.length()-2).toInt();
            int eci=ee.indexOf(':'); uint8_t eh=ee.substring(0,eci).toInt(), em=ee.substring(eci+1,ee.length()-2).toInt();
            String sampm=ss.substring(ss.length()-2), eampm=ee.substring(ee.length()-2);
            exam.startHour = (sampm=="AM") ? (sh==12?0:sh) : (sh==12?12:sh+12);
            exam.endHour   = (eampm=="AM") ? (eh==12?0:eh) : (eh==12?12:eh+12);
            exam.startMin = sm; exam.endMin = em;
            if (exam.startHour<=23 && exam.startMin<=59 && exam.endHour<=23 && exam.endMin<=59) {
              exam.enable(); _clock->resetToClockMode(); _bt.println("Exam set.");
            }
          }
        }
      }
    }
    else if (input=="Info(on)") {
      st.styleModeActive=st.textEffectMode=st.specificAnimationMode=st.daftPunkMode=st.clockMode=false;
      st.mode=18; st.infoModeStartTime=millis(); st.infoDisplayState=0;
      st.infoModeNeedsUpdate=true; st.initialDraw=true; st.displayNeedsUpdate=true;
      _clock->display.clear(); _clock->display.graphic()->clear();
      _bt.println("INFO mode activated.");
    }
    else if (input.startsWith("buzzer(")) {
      int si=input.indexOf('(')+1, ei=input.indexOf(')',si);
      if (ei!=-1) {
        String bs=input.substring(si,ei);
        if (bs=="on")  { _clock->buzzer.setEnabled(true);  _bt.println("Buzzer ON."); }
        else if (bs=="off") { _clock->buzzer.setEnabled(false); _bt.println("Buzzer OFF."); }
      }
    }
    else if (input=="settings") {
      _bt.println("=== SETTINGS ===");
      _bt.print("Brightness: "); _bt.println(st.currentGlobalBrightness);
      _bt.print("Speed: ");      _bt.println(_clock->animation.globalSpeed);
      _bt.print("Clock: ");      _bt.println(st.clockOff?"OFF":"ON");
      _bt.print("Format: ");     _bt.println(st.use12HourFormat?"12h":"24h");
      _bt.print("Alarm: ");      _bt.println(alarm.enabled?"ON":"OFF");
      _bt.print("Exam: ");       _bt.println(exam.enabled?"ON":"OFF");
      _bt.println("================");
    }
    else if (input=="help") {
      _bt.println("=== COMMANDS ===");
      _bt.println("clock on/off / clock off(HH:MM)");
      _bt.println("clock 24 - 24hr format");
      _bt.println("settime(HH:MM:SS) - set RTC time (24h)");
      _bt.println("setdate(DD/MM/YYYY) - set RTC date");
      _bt.println("setcurrent(DD/MM/YYYY HH:MM:SS) - set date+time together");
      _bt.println("style(0-20) - animations");
      _bt.println("textstyle(1-27) <text>");
      _bt.println("time(1) - clock overlay");
      _bt.println("bright(0-15) / speed(10-5000)");
      _bt.println("alarm(HH:MM AM/PM) / alarmoff / todayalarmoff");
      _bt.println("timer(H:M:S) / timer(off)");
      _bt.println("exam(HH:MMam to HH:MMam) / exam(off)");
      _bt.println("Info(on) / buzzer(on/off)");
      _bt.println("passwordchange / logout / settings");
      _bt.println("================");
    }
    else if (input=="logout" || input=="disconnect") {
      password.lock(); _initialConnectionDone = false;
      _bt.println("Logged out.");
    }
    else {
      st.daftPunkMode=false; st.specificAnimationMode=false; st.textEffectMode=false;
      st.clockMode=false; st.styleModeActive=true;
      safeStringCopy(st.newMessage, input.c_str(), sizeof(st.newMessage));
      st.newMessageAvailable=true;
      safeStringCopy(st.lastSavedText, input.c_str(), sizeof(st.lastSavedText));
      _clock->settings.saveLastText(st.lastSavedText);
      _clock->animation.resetMatrix();
      _bt.print("Scrolling: "); _bt.println(input);
    }
  }
};