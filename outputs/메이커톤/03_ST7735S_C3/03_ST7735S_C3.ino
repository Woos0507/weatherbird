#include <Adafruit_GFX.h>
#include <Adafruit_ST7735.h>
#include <SPI.h>
// 1.8-inch 128x160 RGB TFT, ST7735S SPI module.
// Panel initialization (tab variant) still depends on the actual module.
// Software SPI intentionally sets EVERY pin explicitly, avoiding board defaults.
// SCL/SCK=GPIO0, SDA/MOSI=GPIO3, CS=GPIO7, DC=GPIO10, RES=GPIO1.
constexpr int TFT_CS = 7, TFT_DC = 10, TFT_MOSI = 3, TFT_SCK = 0, TFT_RST = 1;
constexpr uint8_t INIT_MODE = INITR_BLACKTAB;
Adafruit_ST7735 tft(TFT_CS, TFT_DC, TFT_MOSI, TFT_SCK, TFT_RST);
void setup() {
  Serial.begin(115200);
  tft.initR(INIT_MODE); tft.setRotation(1); tft.setTextWrap(false);
  Serial.printf("Display: %d x %d\n", tft.width(), tft.height());
}
void loop() {
  tft.fillScreen(ST77XX_RED); delay(800);
  tft.fillScreen(ST77XX_GREEN); delay(800);
  tft.fillScreen(ST77XX_BLUE); delay(800);
  tft.fillScreen(ST77XX_BLACK);
  tft.drawRect(0,0,tft.width(),tft.height(),ST77XX_WHITE);
  tft.setTextSize(2); tft.setTextColor(ST77XX_CYAN);
  tft.setCursor(6,10); tft.print("ST7735S");
  tft.setTextSize(1); tft.setTextColor(ST77XX_WHITE);
  tft.setCursor(6,38); tft.print("ESP32-C3 / SPI");
  tft.setCursor(6,56); tft.print("Gwangju Im-dong");
  tft.setCursor(6,74); tft.print("TEST ONLY: 23.0 C");
  tft.setCursor(6,92); tft.print("NOT LIVE WEATHER");
  Serial.println("Expect RED, GREEN, BLUE, then white border and text.");
  delay(4000);
}
