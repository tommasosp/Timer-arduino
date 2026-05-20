/*
 * Cronometro Arduino con LCD I2C
 * Stopwatch con preset in EEPROM e allarmi multipli
 */

#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <EEPROM.h>

// Pin
#if defined(ARDUINO_ARCH_STM32)
// Blue Pill: PA0-PA4 per pulsanti e buzzer, I2C su PB6/PB7 (Wire default)
#define PIN_START_STOP PA0
#define PIN_PLUS       PA1
#define PIN_MINUS      PA2
#define PIN_RESET      PA3
#define PIN_BUZZER     PA4
#else
// Arduino AVR
#define PIN_START_STOP 2
#define PIN_PLUS       3
#define PIN_MINUS      4
#define PIN_RESET      5
#define PIN_BUZZER     6
#endif

// Debounce
#define DEBOUNCE_MS    50

// EEPROM
#define EEPROM_MAGIC   0xA5
#define EEPROM_ADDR_MAGIC  0
#define EEPROM_ADDR_PRESET 2  // 2 bytes per preset, 3 presets = 6 bytes

// Presets
#define NUM_PRESETS    3
#define PRESET_WARN_SEC 5    // Pre-avviso secondi prima

LiquidCrystal_I2C lcd(0x27, 16, 2);

enum State { IDLE, RUNNING, PAUSED, SETUP };
State state = IDLE;

unsigned long elapsedSeconds = 0;
unsigned long startMillis = 0;
unsigned long pausedAtMillis = 0;

unsigned int presets[NUM_PRESETS] = { 60, 300, 600 };
bool alarmTriggered[NUM_PRESETS] = { false, false, false };
bool warnTriggered[NUM_PRESETS] = { false, false, false };
int setupPresetIdx = 0;

unsigned long lastDisplayUpdate = 0;
unsigned long lastButtonCheck = 0;
uint8_t lastButtonState = 0;

void setup() {
  pinMode(PIN_START_STOP, INPUT_PULLUP);
  pinMode(PIN_PLUS, INPUT_PULLUP);
  pinMode(PIN_MINUS, INPUT_PULLUP);
  pinMode(PIN_RESET, INPUT_PULLUP);
  pinMode(PIN_BUZZER, OUTPUT);
  digitalWrite(PIN_BUZZER, LOW);

  lcd.init();
  lcd.backlight();
  lcd.clear();

  loadPresetsFromEEPROM();
}

void loop() {
  unsigned long now = millis();

  handleButtons(now);
  updateElapsedTime(now);
  checkAlarms(now);
  updateDisplay(now);
}

// --- Format time MM:SS ---
void formatTime(unsigned long seconds, char* buf) {
  unsigned int m = seconds / 60;
  unsigned int s = seconds % 60;
  sprintf(buf, "%02u:%02u", m, s);
}

// --- Buzzer ---
void playBeep(unsigned int durationMs, unsigned int frequencyHz) {
  if (frequencyHz == 0) { delay(durationMs); return; }
  unsigned long periodUs = 1000000UL / frequencyHz;
  unsigned long endTime = millis() + durationMs;
  while (millis() < endTime) {
    digitalWrite(PIN_BUZZER, HIGH);
    delayMicroseconds(periodUs / 2);
    digitalWrite(PIN_BUZZER, LOW);
    delayMicroseconds(periodUs / 2);
  }
  digitalWrite(PIN_BUZZER, LOW);
}

void playAlarmPattern(int presetIdx) {
  switch (presetIdx) {
    case 0: playBeep(200, 880); playBeep(100, 0); playBeep(200, 880); break;
    case 1: playBeep(300, 660); playBeep(150, 0); playBeep(300, 880); break;
    case 2: playBeep(150, 440); playBeep(80, 0); playBeep(150, 550); playBeep(80, 0); playBeep(200, 660); break;
    default: playBeep(300, 880); break;
  }
}

void playWarnBeep() {
  playBeep(80, 660);
}

// --- Buttons with debounce ---
uint8_t readButtonsDebounced(unsigned long now) {
  if (now - lastButtonCheck < DEBOUNCE_MS) return lastButtonState;
  lastButtonCheck = now;
  uint8_t b = 0;
  if (digitalRead(PIN_START_STOP) == LOW) b |= 0x01;
  if (digitalRead(PIN_PLUS) == LOW)      b |= 0x02;
  if (digitalRead(PIN_MINUS) == LOW)    b |= 0x04;
  if (digitalRead(PIN_RESET) == LOW)    b |= 0x08;
  lastButtonState = b;
  return b;
}

void handleButtons(unsigned long now) {
  uint8_t btn = readButtonsDebounced(now);

  if (state == SETUP) {
    if (btn & 0x01) { state = IDLE; savePresetsToEEPROM(); return; }
    if (btn & 0x02) { presets[setupPresetIdx] = min((unsigned int)5999, presets[setupPresetIdx] + 10); return; }
    if (btn & 0x04) { presets[setupPresetIdx] = presets[setupPresetIdx] >= 10 ? presets[setupPresetIdx] - 10 : 0; return; }
    if (btn & 0x08) { setupPresetIdx = (setupPresetIdx + 1) % NUM_PRESETS; return; }
    return;
  }

  if (btn & 0x08) {
    state = IDLE;
    elapsedSeconds = 0;
    resetAlarmFlags();
    return;
  }

  if (btn & 0x01) {
    if (state == IDLE) {
      state = RUNNING;
      startMillis = now - (elapsedSeconds * 1000UL);
    } else if (state == RUNNING) {
      state = PAUSED;
      pausedAtMillis = now;
    } else if (state == PAUSED) {
      state = RUNNING;
      startMillis = now - (elapsedSeconds * 1000UL);
    }
    return;
  }

  if ((state == IDLE || state == PAUSED) && (btn & (0x02 | 0x04))) {
    state = SETUP;
    setupPresetIdx = 0;
    return;
  }
}

void resetAlarmFlags() {
  for (int i = 0; i < NUM_PRESETS; i++) {
    alarmTriggered[i] = false;
    warnTriggered[i] = false;
  }
}

void updateElapsedTime(unsigned long now) {
  if (state == RUNNING) {
    elapsedSeconds = (now - startMillis) / 1000;
  }
}

void checkAlarms(unsigned long now) {
  if (state != RUNNING) return;

  for (int i = 0; i < NUM_PRESETS; i++) {
    if (elapsedSeconds >= presets[i]) {
      if (!alarmTriggered[i]) {
        alarmTriggered[i] = true;
        playAlarmPattern(i);
      }
    } else if (elapsedSeconds >= (unsigned long)(presets[i] - PRESET_WARN_SEC) && presets[i] > PRESET_WARN_SEC) {
      if (!warnTriggered[i]) {
        warnTriggered[i] = true;
        playWarnBeep();
      }
    }
  }
}

void updateDisplay(unsigned long now) {
  if (now - lastDisplayUpdate < 500) return;
  lastDisplayUpdate = now;

  char buf[10];
  formatTime(elapsedSeconds, buf);

  lcd.setCursor(0, 0);
  if (state == SETUP) {
    lcd.print("SETUP P");
    lcd.print(setupPresetIdx + 1);
  } else {
    lcd.print("Time: ");
    lcd.print(buf);
  }

  lcd.setCursor(0, 1);
  if (state == SETUP) {
    formatTime(presets[setupPresetIdx], buf);
    lcd.print("P");
    lcd.print(setupPresetIdx + 1);
    lcd.print(": ");
    lcd.print(buf);
  } else if (state == RUNNING) {
    lcd.print("RUN  ");
  } else if (state == PAUSED) {
    lcd.print("PAUSE");
  } else {
    lcd.print("READY");
  }
}

void loadPresetsFromEEPROM() {
  if (EEPROM.read(EEPROM_ADDR_MAGIC) != EEPROM_MAGIC) return;
  for (int i = 0; i < NUM_PRESETS; i++) {
    int addr = EEPROM_ADDR_PRESET + i * 2;
    uint8_t lo = EEPROM.read(addr);
    uint8_t hi = EEPROM.read(addr + 1);
    unsigned int v = (hi << 8) | lo;
    if (v <= 5999) presets[i] = v;
  }
}

void savePresetsToEEPROM() {
  EEPROM.write(EEPROM_ADDR_MAGIC, EEPROM_MAGIC);
  for (int i = 0; i < NUM_PRESETS; i++) {
    int addr = EEPROM_ADDR_PRESET + i * 2;
    EEPROM.write(addr, presets[i] & 0xFF);
    EEPROM.write(addr + 1, (presets[i] >> 8) & 0xFF);
  }
}
