#include <Adafruit_NeoPixel.h>

Adafruit_NeoPixel ring(12, 6, NEO_GRB + NEO_KHZ800);

void setup() {
  Serial.begin(115200);
  delay(2000);

  ring.begin();
  ring.setBrightness(25);
  ring.fill(ring.Color(255, 0, 0));
  ring.show();

  Serial.println("RED ON");
}

void loop() {
  delay(1000);
}