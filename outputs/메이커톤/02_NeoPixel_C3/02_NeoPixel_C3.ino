#include <Adafruit_NeoPixel.h>
constexpr int LED_COUNT = 12; // Set actual number of LEDs.
constexpr int DATA_PIN = 6;
Adafruit_NeoPixel ring(LED_COUNT, DATA_PIN, NEO_GRB + NEO_KHZ800);
void setup() {
  Serial.begin(115200); ring.begin(); ring.setBrightness(25);
  ring.clear(); ring.show();
}
void showColor(const char *label, uint8_t r, uint8_t g, uint8_t b) {
  Serial.println(label); ring.fill(ring.Color(r,g,b)); ring.show(); delay(1500);
}
void loop() {
  showColor("RED / clear", 255,0,0);
  showColor("BLUE / rain", 0,0,255);
  showColor("WHITE / cloudy", 100,100,100);
  showColor("OFF", 0,0,0);
  Serial.println("One LED at a time: verify count and direction");
  for (int i = 0; i < LED_COUNT; i++) {
    ring.clear(); ring.setPixelColor(i, ring.Color(0,255,0)); ring.show(); delay(200);
  }
}
