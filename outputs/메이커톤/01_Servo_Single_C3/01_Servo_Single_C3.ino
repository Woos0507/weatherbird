#include <Arduino.h>

constexpr int SERVO_PIN = 4;
constexpr int CENTER = 90, MIN_ANGLE = 75, MAX_ANGLE = 105;
const int TARGETS[] = {75, 90, 105, 90};
bool active = false, attached = false;
int angleNow = CENTER, targetIndex = 0;
uint32_t nextMove = 0, nextNotice = 0;

void setServoAngle(int angle) {
  angle = constrain(angle, MIN_ANGLE, MAX_ANGLE);
  uint32_t us = map(angle, 0, 180, 1000, 2000);
  ledcWrite(SERVO_PIN, us * 16383UL / 20000UL);
}

void stopServo() {
  if (attached) ledcDetach(SERVO_PIN);
  attached = false; active = false;
  pinMode(SERVO_PIN, OUTPUT); digitalWrite(SERVO_PIN, LOW);
  Serial.println("STOP: PWM disabled. Send s to run again.");
}

void startTest() {
  if (!attached) {
    attached = ledcAttach(SERVO_PIN, 50, 14);
    if (!attached) { Serial.println("ERROR: PWM attach failed"); return; }
  }
  active = true; angleNow = CENTER; targetIndex = 0;
  setServoAngle(CENTER); nextMove = millis() + 1500;
  Serial.println("START: GPIO4 / 90 -> 75 -> 90 -> 105 -> 90 degrees");
  Serial.println("Send x any time to disable PWM.");
}

void setup() {
  pinMode(SERVO_PIN, OUTPUT); digitalWrite(SERVO_PIN, LOW);
  Serial.begin(115200); delay(1500);
  Serial.println("SINGLE SERVO TEST / GPIO4 / LIMIT 75..105");
  Serial.println("WAIT: No PWM until s. Connect servo first, then send s.");
}

void loop() {
  while (Serial.available()) {
    char command = Serial.read();
    if (command == 's' || command == 'S') startTest();
    if (command == 'x' || command == 'X') stopServo();
  }
  if (active && int32_t(millis() - nextMove) >= 0) {
    int target = TARGETS[targetIndex];
    if (angleNow != target) {
      angleNow += (target > angleNow) ? 1 : -1;
      setServoAngle(angleNow);
      nextMove = millis() + 40;
    } else {
      Serial.printf("Angle command: %d degrees\n", angleNow);
      targetIndex++;
      if (targetIndex >= int(sizeof(TARGETS) / sizeof(TARGETS[0]))) {
        active = false;
        Serial.println("Sequence finished at 90 degrees. Confirm physical motion.");
        Serial.println("Send s to repeat; x to disable holding PWM.");
      } else nextMove = millis() + 800;
    }
  }
  if (!active && int32_t(millis() - nextNotice) >= 0) {
    nextNotice = millis() + 5000;
    Serial.println(attached ? "READY: holding 90 degrees. s=repeat, x=stop" : "WAIT: no PWM. s=start after wiring, x=stop");
  }
  delay(2);
}
