#include <Arduino.h>
// ESP32 core 3.x. Signals: GPIO4 = left, GPIO5 = right.
// Power servos externally. Common GND. Start with horns/wings removed.
constexpr int LEFT = 4, RIGHT = 5;
void angle(int pin, int degrees) {
  uint32_t us = map(constrain(degrees, 0, 180), 0, 180, 1000, 2000);
  ledcWrite(pin, us * 16383UL / 20000UL);
}
void setup() {
  Serial.begin(115200);
  bool a = ledcAttach(LEFT, 50, 14), b = ledcAttach(RIGHT, 50, 14);
  if (!a || !b) { Serial.println("PWM setup failed"); while (true) delay(1000); }
  angle(LEFT, 90); angle(RIGHT, 90);
  delay(3000);
  Serial.println("Servo test: 90 -> 75 -> 90 -> 105 -> 90, mirrored");
}
void loop() {
  const int positions[] = {90, 75, 90, 105, 90};
  for (int p : positions) {
    Serial.printf("LEFT=%d RIGHT=%d\n", p, 180 - p);
    angle(LEFT, p); angle(RIGHT, 180 - p); delay(1200);
  }
  delay(2000);
}
