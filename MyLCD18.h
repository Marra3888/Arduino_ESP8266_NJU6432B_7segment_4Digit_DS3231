#ifndef MYLCD18_H
#define MYLCD18_H

#include <Arduino.h>

class MyLCD18 {
public:
  MyLCD18(uint8_t pinCE, uint8_t pinSCL, uint8_t pinDN, uint8_t pinINH);

  void begin();
  void clear();
  void update();

  // Основной вывод
  void showDigits(uint8_t d1, uint8_t d2, uint8_t d3, uint8_t d4);
  void showNumber(int n);
  void showClock(uint8_t h1, uint8_t h2, uint8_t m1, uint8_t m2, bool colon);
  void showDate(uint8_t day, uint8_t mon);
  void showYear(uint16_t year);

  // Raw
  void showRawSegments(const bool rawCom0[16], const bool rawCom1[16]);

  // Иконки
  void setLeftTop(bool on);
  void setLeftBottom(bool on);
  void setRightTop(bool on);
  void setRightMid(bool on);
  void setRightLow(bool on);
  void setColon(bool on);

  void setAllIcons(bool leftTop,
                   bool leftBottom,
                   bool colon,
                   bool rightTop,
                   bool rightMid,
                   bool rightLow);

  void clearIcons();

  // Анимации
  void animateDigitByRouteLCD(uint8_t digitPos, uint8_t digit, uint16_t stepMs = 120);
  void animateTimeByRouteLCD(uint8_t h1, uint8_t h2, uint8_t m1, uint8_t m2, uint16_t stepMs = 120);
  void showGOOD_LCD(uint16_t holdMs = 1500);

  // Самотест
  void testAll(uint16_t onTime = 700, uint16_t offTime = 200);

  void showGodLCD(uint16_t holdMs = 1500);

  void showGat(uint8_t digitPos);

private:
  uint8_t _pinCE, _pinSCL, _pinDN, _pinINH;

  uint8_t frame[112];
  bool segCom0[16];
  bool segCom1[16];

  void clearFrame();
  void clearSegState();
  void sclPulse();
  void sendFrame();
  void packFrame();
  void setSegState(uint8_t seg, bool com0, bool com1);

  void showDigit1(uint8_t n);
  void showDigit2(uint8_t n);
  void showDigit3(uint8_t n, bool colon);
  void showDigit4(uint8_t n, bool rightTop);

  void clearDigitPos(uint8_t digitPos);
  void setDigitGroup(uint8_t digitPos, uint8_t group, bool on);
  void setDigitSegment(uint8_t digitPos, uint8_t segIdx, bool on);
};

#endif