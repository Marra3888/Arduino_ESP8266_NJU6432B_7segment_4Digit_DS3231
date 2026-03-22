#include <Wire.h>
#include <Ticker.h>
#include <ESP8266WiFi.h>
#include <time.h>

#include <DS3231M.h>
#include "MyLCD18.h"

#define RTC_SDA D2
#define RTC_SCL D1

#define LCD_CE   D5
#define LCD_SCL  D6
#define LCD_DN   D7
#define LCD_INH  D3

DS3231M_Class rtc;
MyLCD18 lcd(LCD_CE, LCD_SCL, LCD_DN, LCD_INH);

// ---------- colon ticker ----------
Ticker colonTicker;
volatile bool colonState = false;
volatile bool colonDirty = false;

void colonTickISR()
{
  colonState = !colonState;
  colonDirty = true;
}

// ---------- modes ----------
enum Mode : uint8_t {
  MODE_TIME = 0,
  MODE_DATE = 1,
  MODE_YEAR = 2
};

Mode mode = MODE_TIME;

const uint32_t T_TIME_MS = 120000;
const uint32_t T_DATE_MS = 4000;
const uint32_t T_YEAR_MS = 4000;

uint32_t modeT0 = 0;

// ---------- wifi ----------
const char* ssidList[] = {
  "TP-LINK_333856",
  "TP-Link_22DC"
};

const char* passList[] = {
  "",
  "Mar4enko2704"
};

const int networkCount = 2;

// ---------- time buffer ----------
uint8_t curH1 = 0, curH2 = 0, curM1 = 0, curM2 = 0;

// ---------- helpers ----------
void showRtcError()
{
  lcd.clear();
  lcd.showDigits(1, 1, 1, 1);
  lcd.setAllIcons(true, true, false, true, true, true);
  lcd.update();
}

void showWifiFail()
{
  lcd.clear();
  lcd.showDigits(1, 1, 1, 1);
  lcd.update();
  delay(500);
}

void readRtcToClockBuffer()
{
  DateTime now = rtc.now();

  uint8_t hour   = now.hour();
  uint8_t minute = now.minute();

  if (hour < 10) {
    curH1 = 0;
    curH2 = hour;
  } else {
    curH1 = hour / 10;
    curH2 = hour % 10;
  }

  curM1 = minute / 10;
  curM2 = minute % 10;
}

void drawTime()
{
  lcd.clear();
  lcd.showClock(curH1, curH2, curM1, curM2, colonState);
  lcd.update();
}

void applyColonIfDirty()
{
  if (!colonDirty) return;
  colonDirty = false;

  if (mode == MODE_TIME) {
    drawTime();
  }
}

void startColonTickerForTime()
{
  colonTicker.detach();
  colonTicker.attach(0.25, colonTickISR);
}

void stopColonTickerAndSet(bool on)
{
  colonTicker.detach();
  colonState = on;
  colonDirty = false;
}

bool waitWifiWithSimpleBlink(uint32_t durationMs)
{
  uint32_t t0 = millis();
  bool state = false;
  uint32_t lastBlink = 0;

  while (WiFi.status() != WL_CONNECTED && (millis() - t0) < durationMs)
  {
    if (millis() - lastBlink >= 120) {
      lastBlink = millis();
      state = !state;

      lcd.clear();
      lcd.setAllIcons(state, state, false, state, state, state);
      lcd.update();
    }

    delay(1);
    yield();
  }

  return WiFi.status() == WL_CONNECTED;
}

bool waitWifiWithGRun(uint32_t durationMs)
{
  const uint16_t stepMs = 120;
  uint8_t pos = 0;
  int8_t dir = +1;
  uint32_t t0 = millis();
  uint32_t tAnim = 0;

  while (WiFi.status() != WL_CONNECTED && (millis() - t0) < durationMs)
  {
    if (millis() - tAnim >= stepMs)
    {
      tAnim = millis();

      // Бегущий G по ячейкам 1..4
      lcd.showGat(pos);

      pos += dir;
      if (pos >= 3) {
        pos = 3;
        dir = -1;
      }
      if (pos == 0) {
        dir = +1;
      }
    }

    delay(1);
    yield();
  }

  return WiFi.status() == WL_CONNECTED;
}

bool adjustRtcFromNtp(long tzOffsetSec = 2 * 3600, long dstOffsetSec = 0)
{
  configTime(tzOffsetSec, dstOffsetSec,
             "pool.ntp.org", "time.nist.gov", "time.google.com");

  const time_t VALID_EPOCH = 1609459200;
  uint32_t t0 = millis();
  time_t nowT = 0;

  while ((nowT = time(nullptr)) < VALID_EPOCH && (millis() - t0) < 15000)
  {
    delay(200);
    yield();
  }

  if (nowT < VALID_EPOCH) return false;

  struct tm tmLocal;
  localtime_r(&nowT, &tmLocal);

  rtc.adjust(DateTime(
    tmLocal.tm_year + 1900,
    tmLocal.tm_mon + 1,
    tmLocal.tm_mday,
    tmLocal.tm_hour,
    tmLocal.tm_min,
    tmLocal.tm_sec
  ));

  return true;
}

void nextMode()
{
  mode = (Mode)((mode + 1) % 3);
  modeT0 = millis();

  DateTime now = rtc.now();

  if (mode == MODE_TIME) {
    readRtcToClockBuffer();
    startColonTickerForTime();

    lcd.animateTimeByRouteLCD(
      (now.hour() < 10) ? 0 : (now.hour() / 10),
      now.hour() % 10,
      now.minute() / 10,
      now.minute() % 10,
      120
    );

    drawTime();
  }
  else if (mode == MODE_DATE) {
    stopColonTickerAndSet(true);

    uint8_t d1 = now.day() / 10;
    uint8_t d2 = now.day() % 10;
    uint8_t d3 = now.month() / 10;
    uint8_t d4 = now.month() % 10;

    lcd.animateTimeByRouteLCD(d1, d2, d3, d4, 90);

    lcd.clear();
    lcd.showDate(now.day(), now.month());
    lcd.update();
  }
  else {
    stopColonTickerAndSet(false);

    uint16_t y = now.year();

    uint8_t d1 = (y / 1000) % 10;
    uint8_t d2 = (y / 100) % 10;
    uint8_t d3 = (y / 10) % 10;
    uint8_t d4 = y % 10;

    lcd.animateTimeByRouteLCD(d1, d2, d3, d4, 70);

    lcd.clear();
    lcd.showYear(y);
    lcd.update();
  }
}

#define ADJUST_AT_BOOT 0

void setup()
{
  delay(1000);

  Wire.begin(RTC_SDA, RTC_SCL);

  lcd.begin();
  lcd.clear();
  lcd.update();

  if (!rtc.begin()) {
    showRtcError();
    while (1) delay(100);
  }

#if ADJUST_AT_BOOT
  rtc.adjust();
#endif

  mode = MODE_TIME;
  modeT0 = millis();
  startColonTickerForTime();

  WiFi.mode(WIFI_STA);
  WiFi.persistent(false);

  bool connected = false;

  for (int i = 0; i < networkCount && !connected; ++i) {
    WiFi.disconnect(true);
    delay(50);
    WiFi.begin(ssidList[i], passList[i]);
    connected = waitWifiWithGRun(10000UL);   // бегущая g остаётся
  }

  if (connected) {
    // вместо God показываем 000
    lcd.clear();
    lcd.showDigits(0, 0, 0, 0);
    lcd.update();
    delay(500);

    if (!adjustRtcFromNtp(2 * 3600, 0)) {
      // fallback if needed:
      // rtc.adjust();
    }
  } else {
    showWifiFail();
  }

  readRtcToClockBuffer();
  drawTime();
}


void loop()
{
  static uint8_t prevH = 255, prevM = 255;
  uint32_t ms = millis();

  uint32_t dwell =
    (mode == MODE_TIME) ? T_TIME_MS :
    (mode == MODE_DATE) ? T_DATE_MS :
                          T_YEAR_MS;

  if (ms - modeT0 >= dwell) {
    nextMode();
  }

  applyColonIfDirty();

  static uint32_t t250 = 0;
  if (ms - t250 >= 250)
  {
    t250 = ms;

    DateTime now = rtc.now();

    switch (mode)
    {
      case MODE_TIME:
        if (now.hour() != prevH || now.minute() != prevM) {
          prevH = now.hour();
          prevM = now.minute();
          readRtcToClockBuffer();
          lcd.animateTimeByRouteLCD((now.hour() < 10) ? 0 : (now.hour() / 10), now.hour() % 10, now.minute() / 10, now.minute() % 10, 60 );
          drawTime();
        }
        break;

      case MODE_DATE:
        lcd.clear();
        lcd.showDate(now.day(), now.month());
        lcd.update();
        break;

      case MODE_YEAR:
        lcd.clear();
        lcd.showYear(now.year());
        lcd.update();
        break;
    }
  }
}