#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <RTClib.h>
#include <EEPROM.h>

#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_RESET    -1
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);

RTC_DS3231 rtc;

const int PIN_BTN_MENU = 2;
const int PIN_BTN_UP   = 3;
const int PIN_BTN_DOWN = 4;
const int PIN_RELAY    = 5;

unsigned long screenTimeoutMs = 120000UL;
bool screenOn = true;
unsigned long lastActivityTime = 0;

bool bootPrimingActive = false;
unsigned long bootPrimingStartTime = 0;
const unsigned long BOOT_PRIMING_DURATION = 10000UL;
const char* BOOT_TEXT = "DOKTER_TRONIK";
struct Settings {
  uint8_t sch1_hour;
  uint8_t sch1_min;
  uint8_t sch2_hour;
  uint8_t sch2_min;
  uint8_t sch3_hour;
  uint8_t sch3_min;
  uint8_t durationMin;
  uint8_t screenOffMin;
  uint8_t language;
  uint8_t magicByte;
} config;

enum MenuState {
  STATE_IDLE = 0,
  SET_RTC_HOUR,
  SET_RTC_MIN,
  SET_SCH1_HOUR,
  SET_SCH1_MIN,
  SET_SCH2_HOUR,
  SET_SCH2_MIN,
  SET_SCH3_HOUR,
  SET_SCH3_MIN,
  SET_DURATION,
  SET_SCREEN_OFF,
  SET_LANGUAGE,
  MENU_MAX_STATES
};

MenuState currentMenu = STATE_IDLE;
int tempRtcHour = 0;
int tempRtcMin = 0;

bool isWatering = false;
unsigned long wateringStartTime = 0;
uint8_t lastTriggerMinute = 99;
unsigned long lastDebounceTime = 0;
const unsigned long debounceDelay = 180;

void loadSettings();
void saveSettings();
void startWatering();
void stopWatering();
void checkSchedule(DateTime now);
void handleButtons(DateTime now);
void updateDisplay(DateTime now);
void showBootLogo();
void wakeScreen();
void checkBootPriming();

#define L(lang_id, lang_en) ((config.language == 1) ? F(lang_en) : F(lang_id))

void setup() {
  pinMode(PIN_BTN_MENU, INPUT_PULLUP);
  pinMode(PIN_BTN_UP, INPUT_PULLUP);
  pinMode(PIN_BTN_DOWN, INPUT_PULLUP);

  pinMode(PIN_RELAY, OUTPUT);
  digitalWrite(PIN_RELAY, HIGH);

  Wire.begin();

  if (!display.begin(SSD1306_SWITCHCAPVCC, 0x3C))
  display.clearDisplay();
  display.display();

  if (!rtc.begin()) {
    display.clearDisplay();
    display.setTextSize(1);
    display.setTextColor(SSD1306_WHITE);
    display.setCursor(10, 25);
    display.print(F("JAM tidak terdeteksi!"));
    display.display();
    while (1);
  }

  loadSettings();
  showBootLogo();
  screenTimeoutMs = (unsigned long)config.screenOffMin * 60000UL;
  if (screenTimeoutMs < 60000UL) screenTimeoutMs = 60000UL;
  lastActivityTime = millis();
  screenOn = true;
  bootPrimingActive = true;
  bootPrimingStartTime = millis();
  digitalWrite(PIN_RELAY, LOW);
}

void loop() {
  DateTime now = rtc.now();
  handleButtons(now);
  checkSchedule(now);
  checkBootPriming();
  updateDisplay(now);
  delay(50);
}

void checkBootPriming() {
  if (bootPrimingActive) {
    if (millis() - bootPrimingStartTime >= BOOT_PRIMING_DURATION) {
      bootPrimingActive = false;
      if (!isWatering) {
        digitalWrite(PIN_RELAY, HIGH);
      }
    }
  }
}


const uint8_t FONT5x7[][7] = {
  // index 0: 'A' (fallback)
  {0b01110,0b10001,0b10001,0b11111,0b10001,0b10001,0b10001},
  // index 1: 'D'
  {0b11110,0b10001,0b10001,0b10001,0b10001,0b10001,0b11110},
  // index 2: 'E'
  {0b11111,0b10000,0b10000,0b11110,0b10000,0b10000,0b11111},
  // index 3: 'I'
  {0b01110,0b00100,0b00100,0b00100,0b00100,0b00100,0b01110},
  // index 4: 'K'
  {0b10001,0b10010,0b10100,0b11000,0b10100,0b10010,0b10001},
  // index 5: 'N'
  {0b10001,0b11001,0b10101,0b10011,0b10001,0b10001,0b10001},
  // index 6: 'O'
  {0b01110,0b10001,0b10001,0b10001,0b10001,0b10001,0b01110},
  // index 7: 'R'
  {0b11110,0b10001,0b10001,0b11110,0b10100,0b10010,0b10001},
  // index 8: 'T'
  {0b11111,0b00100,0b00100,0b00100,0b00100,0b00100,0b00100},
  // index 9: '_'
  {0b00000,0b00000,0b00000,0b00000,0b00000,0b00000,0b11111}
};

int charToIndex(char c) {
  switch (c) {
    case 'D': return 1;
    case 'E': return 2;
    case 'I': return 3;
    case 'K': return 4;
    case 'N': return 5;
    case 'O': return 6;
    case 'R': return 7;
    case 'T': return 8;
    case '_': return 9;
    default:  return 0;
  }
}

#define FONT_W       5
#define FONT_H       7
#define FONT_SPACING 2
#define FONT_SCALE   1
#define FONT_BOLD    1

int measureBootText(const char* text) {
  int len = strlen(text);
  if (len == 0) return 0;
  int charW = FONT_W * FONT_SCALE;
  return (len * charW) + ((len - 1) * FONT_SPACING) + FONT_BOLD;
}

void drawChar5x7(int x, int y, int idx) {
  for (int row = 0; row < FONT_H; row++) {
    uint8_t bits = FONT5x7[idx][row];
    for (int col = 0; col < FONT_W; col++) {
      if (bits & (1 << (FONT_W - 1 - col))) {
        int px = x + col * FONT_SCALE;
        int py = y + row * FONT_SCALE;
        display.fillRect(px, py, FONT_SCALE + FONT_BOLD, FONT_SCALE, SSD1306_WHITE);
      }
    }
  }
}

void drawModernText(int x, int y, const char* text) {
  int cursorX = x;
  int charW = FONT_W * FONT_SCALE;
  int len = strlen(text);

  for (int i = 0; i < len; i++) {
    drawChar5x7(cursorX, y, charToIndex(text[i]));
    cursorX += charW + FONT_SPACING;
  }
}

void drawTextWithFade(int x, int y, const char* text, uint8_t fadeLevel) {
  int cursorX = x;
  int charW = FONT_W * FONT_SCALE;
  int len = strlen(text);

  for (int i = 0; i < len; i++) {
    int idx = charToIndex(text[i]);
    for (int row = 0; row < FONT_H; row++) {
      uint8_t bits = FONT5x7[idx][row];
      for (int col = 0; col < FONT_W; col++) {
        if (bits & (1 << (FONT_W - 1 - col))) {
          int px = cursorX + col * FONT_SCALE;
          int py = y + row * FONT_SCALE;

          for (int dy = 0; dy < FONT_SCALE; dy++) {
            for (int dx = 0; dx < (FONT_SCALE + FONT_BOLD); dx++) {
              int gx = px + dx;
              int gy = py + dy;

              bool keep = true;
              if (fadeLevel > 0) {
                int pattern = ((gx & 3) + ((gy & 3) << 2));
                int threshold = (fadeLevel * 2);
                keep = (pattern >= threshold);
              }

              if (keep) {
                display.drawPixel(gx, gy, SSD1306_WHITE);
              }
            }
          }
        }
      }
    }
    cursorX += charW + FONT_SPACING;
  }
}

void showBootLogo() {
  display.setTextColor(SSD1306_WHITE);

  int textWidth = measureBootText(BOOT_TEXT);
  int textH = FONT_H * FONT_SCALE;
  int textY = (SCREEN_HEIGHT - textH) / 2;
  int centerX = (SCREEN_WIDTH - textWidth) / 2;

  const int step       = 3;
  const int frameDelay = 18;

  int startX = -textWidth - 4;
  int endX   = centerX;

  for (int x = startX; x <= endX; x += step) {
    display.clearDisplay();
    drawModernText(x, textY, BOOT_TEXT);
    display.display();
    delay(frameDelay);
  }

  display.clearDisplay();
  drawModernText(endX, textY, BOOT_TEXT);
  display.display();
  delay(1000);

  for (int f = 0; f <= 8; f++) {
    display.clearDisplay();
    if (f < 8) {
      drawTextWithFade(endX, textY, BOOT_TEXT, (uint8_t)f);
    }
    display.display();
    delay(80);
  }

  display.clearDisplay();
  display.display();
  delay(150);
  // 1x play saja
}

void startWatering() {
  isWatering = true;
  wateringStartTime = millis();
  digitalWrite(PIN_RELAY, LOW);
}

void stopWatering() {
  isWatering = false;
  digitalWrite(PIN_RELAY, HIGH);
}

void checkSchedule(DateTime now) {
  if (!isWatering && now.second() == 0 && now.minute() != lastTriggerMinute) {
    if ((now.hour() == config.sch1_hour && now.minute() == config.sch1_min) ||
        (now.hour() == config.sch2_hour && now.minute() == config.sch2_min) ||
        (now.hour() == config.sch3_hour && now.minute() == config.sch3_min)) {
      lastTriggerMinute = now.minute();
      startWatering();
      wakeScreen();
    }
  }

  if (isWatering) {
    if (millis() - wateringStartTime >= (unsigned long)config.durationMin * 60000UL) {
      stopWatering();
    }
  }
}

void wakeScreen() {
  lastActivityTime = millis();
  if (!screenOn) {
    screenOn = true;
  }
}

void handleButtons(DateTime now) {
  if (millis() - lastDebounceTime < debounceDelay) return;

  bool btnMenu = digitalRead(PIN_BTN_MENU) == LOW;
  bool btnUp   = digitalRead(PIN_BTN_UP) == LOW;
  bool btnDown = digitalRead(PIN_BTN_DOWN) == LOW;

  if (!btnMenu && !btnUp && !btnDown) return;
  lastDebounceTime = millis();

  wakeScreen();

  if (btnMenu) {
    if (currentMenu == STATE_IDLE) {
      tempRtcHour = now.hour();
      tempRtcMin = now.minute();
      currentMenu = SET_RTC_HOUR;
    } else {
      if (currentMenu == SET_RTC_MIN) {
        rtc.adjust(DateTime(now.year(), now.month(), now.day(), tempRtcHour, tempRtcMin, 0));
      }

      currentMenu = (MenuState)(currentMenu + 1);

      if (currentMenu >= MENU_MAX_STATES) {
        currentMenu = STATE_IDLE;
        saveSettings();
        screenTimeoutMs = (unsigned long)config.screenOffMin * 60000UL;
        if (screenTimeoutMs < 60000UL) screenTimeoutMs = 60000UL;
      }
    }
    return;
  }

  if (currentMenu != STATE_IDLE) {
    int delta = btnUp ? 1 : (btnDown ? -1 : 0);
    if (delta == 0) return;

    switch (currentMenu) {
      case SET_RTC_HOUR:   tempRtcHour = (tempRtcHour + delta + 24) % 24; break;
      case SET_RTC_MIN:    tempRtcMin  = (tempRtcMin  + delta + 60) % 60; break;
      case SET_SCH1_HOUR:  config.sch1_hour = (config.sch1_hour + delta + 24) % 24; break;
      case SET_SCH1_MIN:   config.sch1_min  = (config.sch1_min  + delta + 60) % 60; break;
      case SET_SCH2_HOUR:  config.sch2_hour = (config.sch2_hour + delta + 24) % 24; break;
      case SET_SCH2_MIN:   config.sch2_min  = (config.sch2_min  + delta + 60) % 60; break;
      case SET_SCH3_HOUR:  config.sch3_hour = (config.sch3_hour + delta + 24) % 24; break;
      case SET_SCH3_MIN:   config.sch3_min  = (config.sch3_min  + delta + 60) % 60; break;
      case SET_DURATION:
        {
          int newDur = (int)config.durationMin + delta;
          if (newDur < 1) newDur = 1;
          if (newDur > 60) newDur = 60;
          config.durationMin = newDur;
        }
        break;
      case SET_SCREEN_OFF:
        {
          int newOff = (int)config.screenOffMin + delta;
          if (newOff < 1) newOff = 1;
          if (newOff > 60) newOff = 60;
          config.screenOffMin = newOff;
        }
        break;
      case SET_LANGUAGE:
        config.language = (config.language == 0) ? 1 : 0;
        break;
      default:
        break;
    }
  } else {
    if (btnUp) {
      if (isWatering) stopWatering();
      else startWatering();
    }
  }
}

void updateDisplay(DateTime now) {
  if (screenOn && (millis() - lastActivityTime >= screenTimeoutMs)) {
    screenOn = false;
    display.clearDisplay();
    display.display();
  }

  if (!screenOn) return;

  display.clearDisplay();

  if (currentMenu == STATE_IDLE) {
    display.drawRect(0, 0, 128, 64, SSD1306_WHITE);

    display.setTextSize(2);
    display.setCursor(16, 3);
    char bufTime[9];
    snprintf(bufTime, sizeof(bufTime), "%02d:%02d:%02d", now.hour(), now.minute(), now.second());
    display.print(bufTime);

    display.drawLine(2, 21, 126, 21, SSD1306_WHITE);

    char bufSch[16];
    display.setTextSize(1);

    display.setCursor(4, 24);
    display.print(L("PAGI : ", "MORN : "));
    snprintf(bufSch, sizeof(bufSch), "%02d:%02d", config.sch1_hour, config.sch1_min);
    display.print(bufSch);

    display.setCursor(4, 34);
    display.print(L("SIANG: ", "NOON : "));
    snprintf(bufSch, sizeof(bufSch), "%02d:%02d", config.sch2_hour, config.sch2_min);
    display.print(bufSch);

    display.setCursor(4, 44);
    display.print(L("SORE : ", "EVEN  : "));
    snprintf(bufSch, sizeof(bufSch), "%02d:%02d", config.sch3_hour, config.sch3_min);
    display.print(bufSch);

    display.setCursor(4, 55);
    display.print(F("STATUS:"));
    char bufStatus[24];
    if (isWatering) {
      unsigned long elapsed = (millis() - wateringStartTime) / 1000UL;
      unsigned long totalSec = (unsigned long)config.durationMin * 60UL;
      long remainSec = (long)totalSec - (long)elapsed;
      if (remainSec < 0) remainSec = 0;
      unsigned int remMin = remainSec / 60;
      unsigned int remSec = remainSec % 60;
      if (config.language == 1) {
        snprintf(bufStatus, sizeof(bufStatus), "WATER(%u:%02u)", remMin, remSec);
      } else {
        snprintf(bufStatus, sizeof(bufStatus), "SIRAM(%u:%02u)", remMin, remSec);
      }
      display.print(bufStatus);
    } else {
      snprintf(bufStatus, sizeof(bufStatus), "OFF(%dM)", config.durationMin);
      display.print(bufStatus);
    }
  } else {
    display.drawRect(0, 0, 128, 64, SSD1306_WHITE);

    display.setTextSize(1);
    display.setCursor(16, 3);
    display.print(L("[  PENGATURAN  ]", "[   SETTINGS   ]"));
    display.drawLine(2, 13, 126, 13, SSD1306_WHITE);

    display.setCursor(4, 20);

    char valBuf[16] = "";

    switch (currentMenu) {
      case SET_RTC_HOUR:
        display.print(L("Atur JAM:", "Set HOUR:"));
        snprintf(valBuf, sizeof(valBuf), "%02d %s", tempRtcHour, (config.language == 1) ? "HOUR" : "JAM");
        break;
      case SET_RTC_MIN:
        display.print(L("Atur MENIT:", "Set MINUTE:"));
        snprintf(valBuf, sizeof(valBuf), "%02d %s", tempRtcMin, (config.language == 1) ? "MINUTE" : "MENIT");
        break;
      case SET_SCH1_HOUR:
        display.print(L("PAGI (Jam):", "MORN (Hour):"));
        snprintf(valBuf, sizeof(valBuf), "%02d:xx", config.sch1_hour);
        break;
      case SET_SCH1_MIN:
        display.print(L("PAGI (Menit):", "MORN (Min):"));
        snprintf(valBuf, sizeof(valBuf), "%02d:%02d", config.sch1_hour, config.sch1_min);
        break;
      case SET_SCH2_HOUR:
        display.print(L("SIANG (Jam):", "NOON (Hour):"));
        snprintf(valBuf, sizeof(valBuf), "%02d:xx", config.sch2_hour);
        break;
      case SET_SCH2_MIN:
        display.print(L("SIANG (Menit):", "NOON (Min):"));
        snprintf(valBuf, sizeof(valBuf), "%02d:%02d", config.sch2_hour, config.sch2_min);
        break;
      case SET_SCH3_HOUR:
        display.print(L("SORE (Jam):", "EVEN  (Hour):"));
        snprintf(valBuf, sizeof(valBuf), "%02d:xx", config.sch3_hour);
        break;
      case SET_SCH3_MIN:
        display.print(L("SORE (Menit):", "EVEN  (Min):"));
        snprintf(valBuf, sizeof(valBuf), "%02d:%02d", config.sch3_hour, config.sch3_min);
        break;
      case SET_DURATION:
        display.print(L("Durasi Penyiraman:", "Watering Duration:"));
        if (config.language == 1) snprintf(valBuf, sizeof(valBuf), "%d Min", config.durationMin);
        else                       snprintf(valBuf, sizeof(valBuf), "%d Menit", config.durationMin);
        break;
      case SET_SCREEN_OFF:
        display.print(L("LAYAR Mati:", "Screen Off:"));
        if (config.language == 1) snprintf(valBuf, sizeof(valBuf), "%d Min", config.screenOffMin);
        else                       snprintf(valBuf, sizeof(valBuf), "%d Menit", config.screenOffMin);
        break;
      case SET_LANGUAGE:
        display.print(F("BAHASA/LANGUAGE:"));
        if (config.language == 1) snprintf(valBuf, sizeof(valBuf), "ENGLISH");
        else                       snprintf(valBuf, sizeof(valBuf), "INDONESIA");
        break;
      default:
        break;
    }

    display.setTextSize(2);
    display.setCursor(20, 36);
    display.print(valBuf);

    display.setTextSize(1);
    display.setCursor(8, 55);
    display.print(F("[UP/DOWN] [MENU=Next]"));
  }

  display.display();
}

void loadSettings() {
  EEPROM.get(0, config);
  if (config.magicByte != 0x4C) {
    config.sch1_hour = 7;
    config.sch1_min = 0;
    config.sch2_hour = 12;
    config.sch2_min = 0;
    config.sch3_hour = 16;
    config.sch3_min = 0;
    config.durationMin = 1;
    config.screenOffMin = 2;
    config.language = 0;
    config.magicByte = 0x4C;
    saveSettings();
  }
  if (config.durationMin < 1 || config.durationMin > 60)  config.durationMin = 1;
  if (config.screenOffMin < 1 || config.screenOffMin > 60) config.screenOffMin = 2;
  if (config.language > 1) config.language = 0;
  if (config.sch1_hour > 23) config.sch1_hour = 7;
  if (config.sch1_min  > 59) config.sch1_min  = 0;
  if (config.sch2_hour > 23) config.sch2_hour = 12;
  if (config.sch2_min  > 59) config.sch2_min  = 0;
  if (config.sch3_hour > 23) config.sch3_hour = 16;
  if (config.sch3_min  > 59) config.sch3_min  = 0;
}

void saveSettings() {
  EEPROM.put(0, config);
}
