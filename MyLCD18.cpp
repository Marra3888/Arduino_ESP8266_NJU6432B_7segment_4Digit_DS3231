#include "MyLCD18.h"

// Логические группы сегментов для digit2..digit4
enum {
  LCD_AD = 0,
  LCD_BC = 1,
  LCD_FE = 2,
  LCD_G  = 3
};

const uint8_t LCD_DIGIT_ROUTE[10][4] = {
  { LCD_AD, LCD_BC, LCD_FE, 0xFF },       // 0
  { LCD_BC, 0xFF,   0xFF,   0xFF },       // 1
  { LCD_AD, LCD_BC, LCD_G,  LCD_FE },     // 2
  { LCD_AD, LCD_BC, LCD_G,  0xFF },       // 3
  { LCD_FE, LCD_BC, LCD_G,  0xFF },       // 4
  { LCD_AD, LCD_FE, LCD_G,  0xFF },       // 5
  { LCD_AD, LCD_FE, LCD_G,  LCD_BC },     // 6
  { LCD_AD, LCD_BC, 0xFF,   0xFF },       // 7
  { LCD_AD, LCD_BC, LCD_FE, LCD_G },      // 8
  { LCD_AD, LCD_BC, LCD_FE, LCD_G }       // 9
};

// Логические сегменты цифры
enum {
  SEGIDX_A = 0,
  SEGIDX_B,
  SEGIDX_C,
  SEGIDX_D,
  SEGIDX_E,
  SEGIDX_F,
  SEGIDX_G
};

// Маршрут построения цифр по реальным сегментам a..g
const uint8_t DIGIT_ROUTE_REAL[10][7] = {
  { SEGIDX_A, SEGIDX_B, SEGIDX_C, SEGIDX_D, SEGIDX_E, SEGIDX_F, 0xFF }, // 0
  { SEGIDX_B, SEGIDX_C, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF },                 // 1
  { SEGIDX_A, SEGIDX_B, SEGIDX_G, SEGIDX_E, SEGIDX_D, 0xFF, 0xFF },     // 2
  { SEGIDX_A, SEGIDX_B, SEGIDX_G, SEGIDX_C, SEGIDX_D, 0xFF, 0xFF },     // 3
  { SEGIDX_F, SEGIDX_G, SEGIDX_B, SEGIDX_C, 0xFF, 0xFF, 0xFF },         // 4
  { SEGIDX_A, SEGIDX_F, SEGIDX_G, SEGIDX_C, SEGIDX_D, 0xFF, 0xFF },     // 5
  { SEGIDX_A, SEGIDX_F, SEGIDX_G, SEGIDX_C, SEGIDX_D, SEGIDX_E, 0xFF }, // 6
  { SEGIDX_A, SEGIDX_B, SEGIDX_C, 0xFF, 0xFF, 0xFF, 0xFF },             // 7
  { SEGIDX_A, SEGIDX_B, SEGIDX_C, SEGIDX_D, SEGIDX_E, SEGIDX_F, SEGIDX_G }, // 8
  { SEGIDX_A, SEGIDX_B, SEGIDX_C, SEGIDX_D, SEGIDX_F, SEGIDX_G, 0xFF }  // 9
};

MyLCD18::MyLCD18(uint8_t pinCE, uint8_t pinSCL, uint8_t pinDN, uint8_t pinINH)
{
  _pinCE = pinCE;
  _pinSCL = pinSCL;
  _pinDN = pinDN;
  _pinINH = pinINH;
}

void MyLCD18::begin()
{
  pinMode(_pinCE, OUTPUT);
  pinMode(_pinSCL, OUTPUT);
  pinMode(_pinDN, OUTPUT);
  pinMode(_pinINH, OUTPUT);

  digitalWrite(_pinCE, LOW);
  digitalWrite(_pinSCL, LOW);
  digitalWrite(_pinDN, LOW);

  digitalWrite(_pinINH, LOW);
  delay(50);

  clear();
  update();

  digitalWrite(_pinINH, HIGH);
}

void MyLCD18::clearFrame()
{
  for (int i = 0; i < 112; i++) frame[i] = 0;
}

void MyLCD18::clearSegState()
{
  for (int i = 0; i < 16; i++) {
    segCom0[i] = false;
    segCom1[i] = false;
  }
}

void MyLCD18::clear()
{
  clearSegState();
}

void MyLCD18::sclPulse()
{
  digitalWrite(_pinSCL, LOW);
  delayMicroseconds(1);
  digitalWrite(_pinSCL, HIGH);
  delayMicroseconds(1);
}

void MyLCD18::sendFrame()
{
  digitalWrite(_pinCE, HIGH);
  delayMicroseconds(2);

  for (int i = 0; i < 112; i++)
  {
    digitalWrite(_pinDN, frame[i] ? HIGH : LOW);
    delayMicroseconds(1);
    sclPulse();
  }

  delayMicroseconds(2);
  digitalWrite(_pinCE, LOW);
  delayMicroseconds(5);
}

void MyLCD18::setSegState(uint8_t seg, bool com0, bool com1)
{
  if (seg < 1 || seg > 16) return;
  segCom0[seg - 1] = com0;
  segCom1[seg - 1] = com1;
}

void MyLCD18::packFrame()
{
  clearFrame();

  for (int s = 1; s <= 15; s++) {
    int base = (s - 1) * 2;
    frame[base + 0] = segCom0[s - 1] ? 1 : 0;
    frame[base + 1] = segCom1[s - 1] ? 1 : 0;
  }

  // SEG16 special
  frame[30] = segCom1[15] ? 1 : 0;
  frame[31] = segCom0[15] ? 1 : 0;

  frame[111] = 1;
}

void MyLCD18::update()
{
  packFrame();
  sendFrame();
}

// --------------------------------------------------
// RAW SEGMENTS
// --------------------------------------------------
void MyLCD18::showRawSegments(const bool rawCom0[16], const bool rawCom1[16])
{
  for (int i = 0; i < 16; i++) {
    segCom0[i] = rawCom0[i];
    segCom1[i] = rawCom1[i];
  }
}

// --------------------------------------------------
// ICONS
// --------------------------------------------------

void MyLCD18::setLeftTop(bool on)
{
  setSegState(1, on, segCom1[0]);
}

void MyLCD18::setLeftBottom(bool on)
{
  setSegState(1, segCom0[0], on);
}

void MyLCD18::setColon(bool on)
{
  setSegState(8, segCom0[7], on);
}

void MyLCD18::setRightTop(bool on)
{
  setSegState(12, segCom0[11], on);
}

void MyLCD18::setRightMid(bool on)
{
  setSegState(16, on, segCom1[15]);
}

void MyLCD18::setRightLow(bool on)
{
  setSegState(16, segCom0[15], on);
}

void MyLCD18::setAllIcons(bool leftTop,
                          bool leftBottom,
                          bool colon,
                          bool rightTop,
                          bool rightMid,
                          bool rightLow)
{
  setLeftTop(leftTop);
  setLeftBottom(leftBottom);
  setColon(colon);
  setRightTop(rightTop);
  setRightMid(rightMid);
  setRightLow(rightLow);
}

void MyLCD18::clearIcons()
{
  setLeftTop(false);
  setLeftBottom(false);
  setColon(false);
  setRightTop(false);
  setRightMid(false);
  setRightLow(false);
}

// --------------------------------------------------
// DIGITS
// --------------------------------------------------

void MyLCD18::showDigit1(uint8_t n)
{
  setSegState(2, false, false);
  setSegState(3, false, false);

  if (n == 1) {
    setSegState(3, true, true);
  }
  else if (n == 2) {
    setSegState(2, true, true);
    setSegState(3, true, false);
  }
  // n == 0 -> blank
}

void MyLCD18::showDigit2(uint8_t n)
{
  setSegState(4, false, false);
  setSegState(5, false, false);
  setSegState(6, false, false);
  setSegState(7, false, false);

  switch (n)
  {
    case 0: setSegState(5,1,1); setSegState(6,1,1); setSegState(7,1,1); break;
    case 1: setSegState(6,1,1); break;
    case 2: setSegState(4,1,0); setSegState(5,0,1); setSegState(6,1,0); setSegState(7,1,1); break;
    case 3: setSegState(4,1,0); setSegState(6,1,1); setSegState(7,1,1); break;
    case 4: setSegState(4,1,0); setSegState(5,1,0); setSegState(6,1,1); break;
    case 5: setSegState(4,1,0); setSegState(5,1,0); setSegState(6,0,1); setSegState(7,1,1); break;
    case 6: setSegState(4,1,0); setSegState(5,1,1); setSegState(6,0,1); setSegState(7,1,1); break;
    case 7: setSegState(6,1,1); setSegState(7,1,0); break;
    case 8: setSegState(4,1,0); setSegState(5,1,1); setSegState(6,1,1); setSegState(7,1,1); break;
    case 9: setSegState(4,1,0); setSegState(5,1,0); setSegState(6,1,1); setSegState(7,1,1); break;
  }
}

void MyLCD18::showDigit3(uint8_t n, bool colon)
{
  bool g = false;

  setSegState(8,  false, false);
  setSegState(9,  false, false);
  setSegState(10, false, false);
  setSegState(11, false, false);

  switch (n)
  {
    case 0: setSegState(9,1,1); setSegState(10,1,1); setSegState(11,1,1); break;
    case 1: setSegState(10,1,1); break;
    case 2: g=true; setSegState(9,0,1); setSegState(10,1,0); setSegState(11,1,1); break;
    case 3: g=true; setSegState(10,1,1); setSegState(11,1,1); break;
    case 4: g=true; setSegState(9,1,0); setSegState(10,1,1); break;
    case 5: g=true; setSegState(9,1,0); setSegState(10,0,1); setSegState(11,1,1); break;
    case 6: g=true; setSegState(9,1,1); setSegState(10,0,1); setSegState(11,1,1); break;
    case 7: setSegState(10,1,1); setSegState(11,1,0); break;
    case 8: g=true; setSegState(9,1,1); setSegState(10,1,1); setSegState(11,1,1); break;
    case 9: g=true; setSegState(9,1,0); setSegState(10,1,1); setSegState(11,1,1); break;
  }

  setSegState(8, g, colon);
}

void MyLCD18::showDigit4(uint8_t n, bool rightTop)
{
  bool g = false;

  setSegState(12, false, false);
  setSegState(13, false, false);
  setSegState(14, false, false);
  setSegState(15, false, false);

  switch (n)
  {
    case 0: setSegState(13,1,1); setSegState(14,1,1); setSegState(15,1,1); break;
    case 1: setSegState(14,1,1); break;
    case 2: g=true; setSegState(13,0,1); setSegState(14,1,0); setSegState(15,1,1); break;
    case 3: g=true; setSegState(14,1,1); setSegState(15,1,1); break;
    case 4: g=true; setSegState(13,1,0); setSegState(14,1,1); break;
    case 5: g=true; setSegState(13,1,0); setSegState(14,0,1); setSegState(15,1,1); break;
    case 6: g=true; setSegState(13,1,1); setSegState(14,0,1); setSegState(15,1,1); break;
    case 7: setSegState(14,1,1); setSegState(15,1,0); break;
    case 8: g=true; setSegState(13,1,1); setSegState(14,1,1); setSegState(15,1,1); break;
    case 9: g=true; setSegState(13,1,0); setSegState(14,1,1); setSegState(15,1,1); break;
  }

  setSegState(12, g, rightTop);
}

void MyLCD18::showDigits(uint8_t d1, uint8_t d2, uint8_t d3, uint8_t d4)
{
  if (d1 > 2) d1 = 0;
  if (d2 > 9) d2 = 0;
  if (d3 > 9) d3 = 0;
  if (d4 > 9) d4 = 0;

  showDigit1(d1);
  showDigit2(d2);
  showDigit3(d3, false);
  showDigit4(d4, false);
}

void MyLCD18::showNumber(int n)
{
  if (n < 0) n = 0;
  if (n > 2999) n = 2999;

  uint8_t d1 = (n / 1000) % 10;
  uint8_t d2 = (n / 100) % 10;
  uint8_t d3 = (n / 10) % 10;
  uint8_t d4 = n % 10;

  if (n < 1000) d1 = 0;

  showDigits(d1, d2, d3, d4);
}

void MyLCD18::showClock(uint8_t h1, uint8_t h2, uint8_t m1, uint8_t m2, bool colon)
{
  if (h1 > 2) h1 = 0;
  if (h2 > 9) h2 = 0;
  if (m1 > 5) m1 = 0;
  if (m2 > 9) m2 = 0;

  showDigit1(h1);
  showDigit2(h2);
  showDigit3(m1, colon);
  showDigit4(m2, false);
}

void MyLCD18::showDate(uint8_t day, uint8_t mon)
{
  uint8_t d1 = day / 10;
  uint8_t d2 = day % 10;
  uint8_t d3 = mon / 10;
  uint8_t d4 = mon % 10;

  clear();
  showDigits(d1, d2, d3, d4);
  setColon(true);
}

void MyLCD18::showYear(uint16_t year)
{
  uint8_t d1 = (year / 1000) % 10;
  uint8_t d2 = (year / 100) % 10;
  uint8_t d3 = (year / 10) % 10;
  uint8_t d4 = year % 10;

  clear();
  showDigits(d1, d2, d3, d4);
  setColon(false);
}

// --------------------------------------------------
// ANIMATION HELPERS
// --------------------------------------------------
void MyLCD18::clearDigitPos(uint8_t digitPos)
{
  switch (digitPos)
  {
    case 2:
      setSegState(4, false, false);
      setSegState(5, false, false);
      setSegState(6, false, false);
      setSegState(7, false, false);
      break;

    case 3:
      setSegState(8, false, false);
      setSegState(9, false, false);
      setSegState(10, false, false);
      setSegState(11, false, false);
      break;

    case 4:
      setSegState(12, false, false);
      setSegState(13, false, false);
      setSegState(14, false, false);
      setSegState(15, false, false);
      break;
  }
}

void MyLCD18::setDigitGroup(uint8_t digitPos, uint8_t group, bool on)
{
  if (!on) return;

  switch (digitPos)
  {
    case 2:
      if (group == LCD_G)  setSegState(4,  true, false);
      if (group == LCD_FE) setSegState(5,  true, true);
      if (group == LCD_BC) setSegState(6,  true, true);
      if (group == LCD_AD) setSegState(7,  true, true);
      break;

    case 3:
      if (group == LCD_G)  setSegState(8,  true, false);
      if (group == LCD_FE) setSegState(9,  true, true);
      if (group == LCD_BC) setSegState(10, true, true);
      if (group == LCD_AD) setSegState(11, true, true);
      break;

    case 4:
      if (group == LCD_G)  setSegState(12, true, false);
      if (group == LCD_FE) setSegState(13, true, true);
      if (group == LCD_BC) setSegState(14, true, true);
      if (group == LCD_AD) setSegState(15, true, true);
      break;
  }
}

void MyLCD18::setDigitSegment(uint8_t digitPos, uint8_t segIdx, bool on)
{
  if (!on) return;

  switch (digitPos)
  {
    case 2: // digit2: seg4..7
      switch (segIdx)
      {
        case SEGIDX_A: setSegState(7, true, segCom1[6]); break;   // a on AD/COM0
        case SEGIDX_B: setSegState(6, true, segCom1[5]); break;   // b on BC/COM0
        case SEGIDX_C: setSegState(6, segCom0[5], true); break;   // c on BC/COM1
        case SEGIDX_D: setSegState(7, segCom0[6], true); break;   // d on AD/COM1
        case SEGIDX_E: setSegState(5, segCom0[4], true); break;   // e on FE/COM1
        case SEGIDX_F: setSegState(5, true, segCom1[4]); break;   // f on FE/COM0
        case SEGIDX_G: setSegState(4, true, false); break;        // g on G/COM0
      }
      break;

    case 3: // digit3: seg8..11
      switch (segIdx)
      {
        case SEGIDX_A: setSegState(11, true, segCom1[10]); break;
        case SEGIDX_B: setSegState(10, true, segCom1[9]); break;
        case SEGIDX_C: setSegState(10, segCom0[9], true); break;
        case SEGIDX_D: setSegState(11, segCom0[10], true); break;
        case SEGIDX_E: setSegState(9, segCom0[8], true); break;
        case SEGIDX_F: setSegState(9, true, segCom1[8]); break;
        case SEGIDX_G: setSegState(8, true, segCom1[7]); break;   // pin10 COM0=g, COM1=: не трогаем colon
      }
      break;

    case 4: // digit4: seg12..15
      switch (segIdx)
      {
        case SEGIDX_A: setSegState(15, true, segCom1[14]); break;
        case SEGIDX_B: setSegState(14, true, segCom1[13]); break;
        case SEGIDX_C: setSegState(14, segCom0[13], true); break;
        case SEGIDX_D: setSegState(15, segCom0[14], true); break;
        case SEGIDX_E: setSegState(13, segCom0[12], true); break;
        case SEGIDX_F: setSegState(13, true, segCom1[12]); break;
        case SEGIDX_G: setSegState(12, true, segCom1[11]); break; // pin14 COM0=g, COM1=R-top
      }
      break;
  }
}

void MyLCD18::animateDigitByRouteLCD(uint8_t digitPos, uint8_t digit, uint16_t stepMs)
{
  clearDigitPos(digitPos);
  update();

  // digit1 отдельный нестандартный
  if (digitPos == 1) {
    showDigit1(digit);
    update();
    delay(stepMs);
    return;
  }

  for (uint8_t i = 0; i < 7; i++)
  {
    uint8_t segIdx = DIGIT_ROUTE_REAL[digit][i];
    if (segIdx == 0xFF) break;

    setDigitSegment(digitPos, segIdx, true);
    update();
    delay(stepMs);
  }
}

void MyLCD18::animateTimeByRouteLCD(uint8_t h1, uint8_t h2, uint8_t m1, uint8_t m2, uint16_t stepMs)
{
  clear();
  update();

  animateDigitByRouteLCD(1, h1, stepMs);
  animateDigitByRouteLCD(2, h2, stepMs);
  animateDigitByRouteLCD(3, m1, stepMs);
  animateDigitByRouteLCD(4, m2, stepMs);
}

void MyLCD18::showGodLCD(uint16_t holdMs)
{
  clear();

  // digit1 пусто

  // digit2 = G
  clearDigitPos(2);
  setDigitGroup(2, LCD_AD, true);
  setDigitGroup(2, LCD_FE, true);
  setDigitGroup(2, LCD_G,  true);

  // digit3 = o
  clearDigitPos(3);
  setDigitGroup(3, LCD_BC, true);
  setDigitGroup(3, LCD_FE, true);
  setDigitGroup(3, LCD_G,  true);

  // digit4 = d
  clearDigitPos(4);
  setDigitGroup(4, LCD_AD, true);
  setDigitGroup(4, LCD_BC, true);
  setDigitGroup(4, LCD_G,  true);

  update();
  delay(holdMs);
}

// --------------------------------------------------
// TEST ALL
// --------------------------------------------------
void MyLCD18::testAll(uint16_t onTime, uint16_t offTime)
{
  for (uint8_t seg = 1; seg <= 16; seg++)
  {
    clear();
    setSegState(seg, true, false);
    update();
    delay(onTime);

    clear();
    update();
    delay(offTime);

    clear();
    setSegState(seg, false, true);
    update();
    delay(onTime);

    clear();
    update();
    delay(offTime);
  }

  clear();
  showDigits(1, 8, 8, 8);
  setAllIcons(true, true, true, true, true, true);
  update();
  delay(onTime);

  clear();
  update();
  delay(offTime);
}

void MyLCD18::showGat(uint8_t digitPos)
{
  clear();

  switch (digitPos)
  {
    case 0:
      // digit1 special
      setSegState(2, false, true);   // a+g
      break;

    case 1:
      // digit2 g
      setSegState(4, true, false);
      break;

    case 2:
      // digit3 g
      setSegState(8, true, false);
      break;

    case 3:
      // digit4 g
      setSegState(12, true, false);
      break;
  }

  update();
}