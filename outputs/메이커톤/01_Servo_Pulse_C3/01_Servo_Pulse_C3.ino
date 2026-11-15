#include <Arduino.h>
// One brief center command. No automatic motion on boot and no sweep.
constexpr int LEFT_PIN=4, RIGHT_PIN=5;
int activePin=-1;
uint32_t started=0;
void stopPulse() {
  if(activePin>=0) {
    ledcDetach(activePin);
    pinMode(activePin,OUTPUT);digitalWrite(activePin,LOW);
    Serial.println("STOP: control signal disabled (servo power is still connected)");
  }
  activePin=-1;
}
void startPulse(int pin) {
  stopPulse();
  if(!ledcAttach(pin,50,14)){Serial.println("ERROR: PWM attach failed");return;}
  activePin=pin;started=millis();
  ledcWrite(pin,1500UL*16383UL/20000UL);
  Serial.printf("CENTER: GPIO%d / 1500us / 200ms only\n",pin);
}
void setup() {
  pinMode(LEFT_PIN,OUTPUT);digitalWrite(LEFT_PIN,LOW);
  pinMode(RIGHT_PIN,OUTPUT);digitalWrite(RIGHT_PIN,LOW);
  Serial.begin(115200);delay(1500);
  Serial.println("WAIT: no PWM. l=left brief center, r=right brief center, x=stop");
}
void loop() {
  if(activePin>=0 && uint32_t(millis()-started)>=200)stopPulse();
  while(Serial.available()) {
    char c=Serial.read();
    if(c=='x'||c=='X')stopPulse();
    if(c=='l'||c=='L')startPulse(LEFT_PIN);
    if(c=='r'||c=='R')startPulse(RIGHT_PIN);
  }
  delay(1);
}
