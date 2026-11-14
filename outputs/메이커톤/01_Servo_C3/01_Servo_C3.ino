#include <Arduino.h>

const int LEFT_SERVO = 4;
const int RIGHT_SERVO = 5;

void setAngle(int pin, int angle) {
  angle = constrain(angle, 0, 180);

  // 50Hz 주기에서 1000~2000µs 펄스 사용
  uint32_t pulseUs = map(angle, 0, 180, 1000, 2000);
  uint32_t duty = pulseUs * 16383UL / 20000UL;

  ledcWrite(pin, duty);
}

void setup() {
  Serial.begin(115200);
  delay(2000);

  bool leftOK = ledcAttach(LEFT_SERVO, 50, 14);
  bool rightOK = ledcAttach(RIGHT_SERVO, 50, 14);

  if (!leftOK || !rightOK) {
    Serial.println("Servo PWM setup failed");
    while (true) {
      delay(1000);
    }
  }

  setAngle(LEFT_SERVO, 90);
  setAngle(RIGHT_SERVO, 90);

  Serial.println("Servo test start: center 90 degrees");
  delay(3000);
}

void loop() {
  const int positions[] = {90, 75, 90, 105, 90};

  for (int angle : positions) {
    setAngle(LEFT_SERVO, angle);
    setAngle(RIGHT_SERVO, 180 - angle);

    Serial.print("LEFT: ");
    Serial.print(angle);
    Serial.print(" / RIGHT: ");
    Serial.println(180 - angle);

    delay(1200);
  }

  delay(2000);
}