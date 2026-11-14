#include <MCUFRIEND_kbv.h>
#include <Adafruit_GFX.h>
MCUFRIEND_kbv tft;
constexpr uint16_t FORCE_LCD_ID = 0; // Use 0x9341 only after confirming controller.
void setup() {
  Serial.begin(115200);
  uint16_t id = tft.readID();
  Serial.print("LCD ID = 0x"); Serial.println(id,HEX);
  tft.begin(FORCE_LCD_ID ? FORCE_LCD_ID : id); tft.setRotation(1);
}
void loop() {
  tft.fillScreen(0xF800); delay(800);
  tft.fillScreen(0x07E0); delay(800);
  tft.fillScreen(0x001F); delay(800);
  tft.fillScreen(0);
  tft.drawRect(0,0,tft.width(),tft.height(),0xFFFF);
  tft.setTextColor(0xFFFF); tft.setTextSize(3); tft.setCursor(12,30);
  tft.println(F("UNO TFT OK"));
  tft.setTextSize(2); tft.setCursor(12,90); tft.println(F("ILI9341 / 240x320"));
  tft.setCursor(12,140); tft.println(F("TEST ONLY"));
  delay(4000);
}
