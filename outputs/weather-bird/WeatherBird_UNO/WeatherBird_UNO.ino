#include <Arduino.h>
#include <MCUFRIEND_kbv.h>
#include <Adafruit_GFX.h>
#include <stdlib.h>

MCUFRIEND_kbv tft;
constexpr uint16_t BLACK = 0x0000, WHITE = 0xFFFF, CYAN = 0x07FF;
constexpr uint16_t RED = 0xF800, YELLOW = 0xFFE0, GREEN = 0x07E0;
// Set 0x9341 only if chip identification fails AND ILI9341 is confirmed.
constexpr uint16_t FORCE_LCD_ID = 0;
char rx[96];
uint8_t used = 0;
bool overflowed = false, haveData = false;
uint32_t lastPacket = 0, lastDraw = 0;
int demo = 0, temp10 = -9999, sky = 0, pty = -1, pm10 = -1, pm25 = -1, forecast = -1;
long weatherAge = -1, airAge = -1;

// Fixed buffer; no dynamic String allocations on the UNO's 2 KB RAM.
bool parsePacket(char *line) {
  if (line[0] != 'W' || line[1] != ',') return false;
  long values[10]; char *p = line + 2;
  for (uint8_t i = 0; i < 10; i++) {
    char *end; values[i] = strtol(p, &end, 10);
    if (p == end || (i < 9 ? *end != ',' : *end != '\0')) return false;
    p = end + 1;
  }
  if (values[0] != 1 || values[1] < 0 || values[1] > 1 ||
      (values[2] != -9999 && (values[2] < -800 || values[2] > 700)) ||
      (values[3] != 0 && values[3] != 1 && values[3] != 3 && values[3] != 4) ||
      values[4] < -1 || values[4] > 7 || values[5] < -1 || values[5] > 10000 ||
      values[6] < -1 || values[6] > 10000 || values[7] < -1 || values[8] < -1 ||
      (values[9] != -1 && (values[9] < 0 || values[9] > 2359 || values[9] % 100 > 59))) return false;
  demo = values[1]; temp10 = values[2]; sky = values[3]; pty = values[4];
  pm10 = values[5]; pm25 = values[6]; weatherAge = values[7]; airAge = values[8]; forecast = values[9];
  haveData = true; lastPacket = millis(); return true;
}

void lineAt(int y, uint16_t color) {
  tft.setCursor(8, y); tft.setTextColor(color, BLACK); tft.setTextSize(2);
}

void drawScreen() {
  // Only refresh the data area once per second to limit flicker.
  tft.fillRect(0, 32, 320, 208, BLACK);
  if (!haveData || uint32_t(millis() - lastPacket) > 5000) {
    lineAt(55, YELLOW); tft.print(F("WAITING FOR C3"));
    lineAt(90, WHITE); tft.print(F("Check GPIO3 -> D0"));
    return;
  }
  long elapsed = (millis() - lastPacket) / 1000;
  bool weatherOK = weatherAge >= 0 && weatherAge + elapsed <= 1800;
  bool airOK = airAge >= 0 && airAge + elapsed <= 10800;
  bool bad = airOK && (pm10 >= 81 || pm25 >= 36);
  lineAt(38, demo ? YELLOW : GREEN);
  tft.print(demo ? F("DEMO / TEST DATA") : F("LIVE / API DATA"));
  lineAt(65, CYAN);
  if (!weatherOK) tft.print(F("WEATHER: NO FRESH DATA"));
  else {
    tft.print(F("WEATHER: "));
    if (pty == 3 || pty == 7) tft.print(F("SNOW"));
    else if (pty > 0) tft.print(F("RAIN / PRECIP"));
    else if (sky == 1) tft.print(F("CLEAR"));
    else tft.print(F("CLOUDY"));
  }
  lineAt(91, WHITE); tft.print(F("TEMP: "));
  if (!weatherOK || temp10 == -9999) tft.print(F("--"));
  else { if (temp10 < 0) tft.print('-'); int n = abs(temp10); tft.print(n / 10); tft.print('.'); tft.print(n % 10); }
  tft.print(F(" C"));
  lineAt(117, WHITE); tft.print(F("PM10: "));
  if (airOK && pm10 >= 0) tft.print(pm10); else tft.print(F("--"));
  tft.print(F("  PM2.5: "));
  if (airOK && pm25 >= 0) tft.print(pm25); else tft.print(F("--"));
  lineAt(143, bad ? RED : WHITE);
  if (!airOK || (pm10 < 0 && pm25 < 0)) tft.print(F("AIR: NO FRESH DATA"));
  else if (bad) tft.print(F("AIR: HIGH / FLAPPING"));
  else if (pm10 < 0 || pm25 < 0) tft.print(F("AIR: PARTIAL DATA"));
  else tft.print(F("AIR: BELOW TRIGGER"));
  lineAt(170, WHITE); tft.print(F("FORECAST "));
  if (weatherOK && forecast >= 0) {
    if (forecast / 100 < 10) tft.print('0'); tft.print(forecast / 100); tft.print(':');
    if (forecast % 100 < 10) tft.print('0'); tft.print(forecast % 100);
  } else tft.print(F("--:--"));
  lineAt(197, WHITE); tft.print(F("AIR AGE: "));
  if (airAge >= 0) { tft.print((airAge + elapsed) / 60); tft.print(F(" min")); }
  else tft.print(F("--"));
}

void setup() {
  Serial.begin(9600); // D0/RX receives C3 packets. Disconnect D0 while uploading.
  uint16_t id = FORCE_LCD_ID ? FORCE_LCD_ID : tft.readID();
  tft.begin(id); tft.setRotation(1); tft.fillScreen(BLACK);
  lineAt(8, CYAN); tft.print(F("WEATHER BIRD"));
  drawScreen();
}

void loop() {
  while (Serial.available()) {
    char c = Serial.read();
    if (c == '\r') continue;
    if (c == '\n') {
      if (!overflowed) { rx[used] = '\0'; parsePacket(rx); }
      used = 0; overflowed = false;
    } else if (!overflowed) {
      if (used < sizeof(rx) - 1) rx[used++] = c;
      else overflowed = true;
    }
  }
  if (uint32_t(millis() - lastDraw) >= 1000) { lastDraw = millis(); drawScreen(); }
}
