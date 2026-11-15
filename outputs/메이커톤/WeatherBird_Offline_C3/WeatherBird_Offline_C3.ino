#include <Arduino.h>
#include <Adafruit_GFX.h>
#include <Adafruit_ST7735.h>
#include <Adafruit_NeoPixel.h>
#include <math.h>
#include "Config.h"
#include "Snapshot.h"
#include "Screens.h"

// No WiFi, HTTP, NTP or credentials. The four supplied screens are a demo cycle.
Adafruit_ST7735 tft(TFT_CS, TFT_DC, TFT_MOSI, TFT_SCK, TFT_RST);
Adafruit_NeoPixel pixels(PIXEL_COUNT, PIXEL_PIN, NEO_GRB + NEO_KHZ800);
bool servoReady = false;
int currentLeft = LEFT_CENTER, currentRight = RIGHT_CENTER;
uint8_t screenIndex = 0;
uint32_t lastScreenAt = 0;

bool badAir() { return Snapshot::PM10 >= 81 || Snapshot::PM25 >= 36; }

void drawScreen() {
  tft.drawRGBBitmap(0, 0, SCREEN_IMAGES[screenIndex], 160, 128);
  Serial.printf("SCREEN: %s / %lu ms per screen\n", SCREEN_NAMES[screenIndex], (unsigned long)SCREEN_INTERVAL_MS);
}

void updateScreenCycle() {
  uint32_t elapsed = uint32_t(millis() - lastScreenAt);
  if (elapsed >= SCREEN_INTERVAL_MS) {
    uint32_t steps = elapsed / SCREEN_INTERVAL_MS;
    screenIndex = (screenIndex + steps) % SCREEN_COUNT;
    lastScreenAt += steps * SCREEN_INTERVAL_MS;
    drawScreen();
  }
}

void setServo(int pin, int target, int center) {
  target = constrain(target,center-15,center+15);
  uint32_t us = map(target,0,180,1000,2000);
  ledcWrite(pin,us*16383UL/20000UL);
}

void setup() {
  Serial.begin(115200); delay(1500);
  tft.initR(INITR_BLACKTAB); tft.setRotation(1);
  screenIndex = 0; drawScreen(); lastScreenAt = millis();
  if (ENABLE_PIXELS) {
    pixels.begin(); pixels.setBrightness(PIXEL_BRIGHTNESS);
    uint32_t color=Snapshot::PTY>0?pixels.Color(0,0,255):
      Snapshot::SKY==1?pixels.Color(255,0,0):pixels.Color(100,100,100);
    pixels.fill(color); pixels.show();
  }
  bool left=SERVO_COUNT<1 || ledcAttach(LEFT_PIN,50,14);
  bool right=SERVO_COUNT<2 || ledcAttach(RIGHT_PIN,50,14);
  servoReady=SERVO_COUNT>0 && left && right;
  if (SERVO_COUNT>=1 && left) setServo(LEFT_PIN,LEFT_CENTER,LEFT_CENTER);
  if (SERVO_COUNT>=2 && right) setServo(RIGHT_PIN,RIGHT_CENTER,RIGHT_CENTER);
  Serial.println("WEATHERBIRD OFFLINE / FOUR KOREAN DEMO SCREENS");
  Serial.println("CLOCK (fixed 10:21) -> SUN -> RAIN -> CLOUD, 7 seconds each");
  Serial.println("Weather screens are presentation examples, not live conditions.");
  Serial.print("Fetched: "); Serial.println(Snapshot::FETCHED_KST);
  Serial.print("Forecast: "); Serial.println(Snapshot::FORECAST_KST);
  Serial.print("Air observed: "); Serial.println(Snapshot::AIR_OBSERVED_KST);
  Serial.printf("Temp=%.1fC Sky=%d PTY=%d PM10=%d PM2.5=%d\n",
    Snapshot::TEMP10/10.0,Snapshot::SKY,Snapshot::PTY,Snapshot::PM10,Snapshot::PM25);
  Serial.println(badAir()?"Air trigger: HIGH":"Air trigger: BELOW THRESHOLD; wings stay centered");
  Serial.println("No Wi-Fi, no NTP, no network requests, no automatic refresh.");
}

void loop() {
  updateScreenCycle();
  static uint32_t lastTick=0;
  if (servoReady && uint32_t(millis()-lastTick)>=20) {
    lastTick=millis();
    uint32_t phase=millis()%5000;
    int offset=badAir() && phase<2000 ? lroundf(WING_AMPLITUDE*sinf(phase*2*PI/1000)) : 0;
    int left=LEFT_CENTER+offset,right=RIGHT_CENTER-offset;
    currentLeft+=(left>currentLeft)-(left<currentLeft);
    currentRight+=(right>currentRight)-(right<currentRight);
    if (SERVO_COUNT>=1) setServo(LEFT_PIN,currentLeft,LEFT_CENTER);
    if (SERVO_COUNT>=2) setServo(RIGHT_PIN,currentRight,RIGHT_CENTER);
  }
  delay(2);
}
