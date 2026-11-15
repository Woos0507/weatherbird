#include <Adafruit_GFX.h>
#include <Adafruit_ST7735.h>
#include <SPI.h>

constexpr int TFT_SCK  = 0;   // SCL
constexpr int TFT_MOSI = 3;   // SDA
constexpr int TFT_RST  = 1;
constexpr int TFT_CS   = 7;
constexpr int TFT_DC   = 10;

// 소프트웨어 SPI: 위에서 지정한 핀 사용
Adafruit_ST7735 tft(
  TFT_CS, TFT_DC, TFT_MOSI, TFT_SCK, TFT_RST
);

void setup() {
  Serial.begin(115200);
  delay(2000);

  tft.initR(INITR_BLACKTAB);
  tft.setRotation(1);

  Serial.println("TFT initialized");
}

void loop() {
  Serial.println("RED");
  tft.fillScreen(ST77XX_RED);
  delay(1000);

  Serial.println("GREEN");
  tft.fillScreen(ST77XX_GREEN);
  delay(1000);

  Serial.println("BLUE");
  tft.fillScreen(ST77XX_BLUE);
  delay(1000);

  tft.fillScreen(ST77XX_BLACK);
  tft.setTextColor(ST77XX_WHITE);
  tft.setTextSize(2);
  tft.setCursor(10, 20);
  tft.println("TFT OK!");

  delay(2000);
}