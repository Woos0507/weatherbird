#include <Arduino.h>
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>
#include <Adafruit_NeoPixel.h>
#include <time.h>
#include <math.h>
#include "Config.h"

// Requires Espressif Arduino core 3.x (uses pin-based LEDC API).
struct BirdData {
  int temp10 = -9999, sky = 0, pty = -1, pm10 = -1, pm25 = -1;
  time_t weatherFetched = 0, airObserved = 0;
  int forecastHHMM = -1;
};
BirdData sharedData;
SemaphoreHandle_t dataMutex;
Adafruit_NeoPixel pixels(PIXEL_COUNT, PIXEL_PIN, NEO_GRB + NEO_KHZ800);
HardwareSerial screenLink(1);
bool servoReady = false;

String encodeURL(const String &value) {
  const char *hex = "0123456789ABCDEF";
  String out;
  for (size_t i = 0; i < value.length(); i++) {
    uint8_t c = value[i];
    if ((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') ||
        (c >= '0' && c <= '9') || c == '-' || c == '_' || c == '.' || c == '~') out += char(c);
    else { out += '%'; out += hex[c >> 4]; out += hex[c & 15]; }
  }
  return out;
}

// Keep only fields used by this project, rather than buffering all API data.
bool getJSON(const String &url, JsonDocument &doc, JsonDocument &filter) {
  WiFiClientSecure tls;
  if (ALLOW_INSECURE_TLS) tls.setInsecure();
  else {
    if (!strlen(API_ROOT_CA)) { Serial.println("Missing API_ROOT_CA"); return false; }
    tls.setCACert(API_ROOT_CA);
  }
  HTTPClient http;
  http.setConnectTimeout(8000);
  http.setTimeout(8000);
  http.useHTTP10(true); // Unchunked stream for ArduinoJson.
  if (!http.begin(tls, url)) return false;
  int status = http.GET();
  if (status != 200) {
    Serial.printf("HTTP error: %d (URL/key hidden)\n", status);
    http.end(); return false;
  }
  auto error = deserializeJson(doc, http.getStream(), DeserializationOption::Filter(filter));
  http.end();
  if (error) { Serial.printf("JSON error: %s\n", error.c_str()); return false; }
  const char *code = doc["response"]["header"]["resultCode"] | "";
  if (strcmp(code, "00") && strcmp(code, "0")) {
    Serial.println("API rejected request; check activation/key/quota."); return false;
  }
  return true;
}

bool parseNumber(const char *s, int &value) {
  if (!s || !*s) return false;
  char *end;
  long n = strtol(s, &end, 10);
  if (*end || n < 0 || n > 10000) return false;
  value = n; return true;
}

bool fetchWeather(BirdData &out) {
  time_t now = time(nullptr);
  // HH:30 forecast normally available around HH:45. Margin crosses dates safely.
  time_t base = now - 45 * 60;
  tm b, n; localtime_r(&base, &b); localtime_r(&now, &n);
  char date[9], baseTime[5], nowSlot[13];
  strftime(date, sizeof(date), "%Y%m%d", &b);
  snprintf(baseTime, sizeof(baseTime), "%02d30", b.tm_hour);
  strftime(nowSlot, sizeof(nowSlot), "%Y%m%d%H%M", &n);
  String url = "https://apis.data.go.kr/1360000/VilageFcstInfoService_2.0/getUltraSrtFcst?serviceKey=";
  url += encodeURL(KMA_KEY);
  url += "&pageNo=1&numOfRows=1000&dataType=JSON&base_date=";
  url += date; url += "&base_time="; url += baseTime;
  url += "&nx="; url += KMA_NX; url += "&ny="; url += KMA_NY;
  JsonDocument doc, filter;
  filter["response"]["header"]["resultCode"] = true;
  JsonObject f = filter["response"]["body"]["items"]["item"][0].to<JsonObject>();
  f["category"] = true; f["fcstDate"] = true;
  f["fcstTime"] = true; f["fcstValue"] = true;
  if (!getJSON(url, doc, filter)) return false;
  JsonArray items = doc["response"]["body"]["items"]["item"].as<JsonArray>();
  String slot;
  for (JsonObject item : items) {
    String key = String(item["fcstDate"] | "") + (item["fcstTime"] | "");
    if (key.length() == 12 && key.compareTo(nowSlot) >= 0 &&
        (!slot.length() || key.compareTo(slot) < 0)) slot = key;
  }
  if (!slot.length()) return false;
  int temp = -9999, sky = 0, pty = -1;
  for (JsonObject item : items) {
    String key = String(item["fcstDate"] | "") + (item["fcstTime"] | "");
    if (key != slot) continue;
    const char *category = item["category"] | "";
    const char *value = item["fcstValue"] | "";
    char *end;
    double number = strtod(value, &end);
    if (!*value || *end || !isfinite(number)) continue;
    if (!strcmp(category, "T1H") && number >= -80 && number <= 70) temp = lround(number * 10);
    if (!strcmp(category, "SKY") && (number == 1 || number == 3 || number == 4)) sky = number;
    if (!strcmp(category, "PTY") && number >= 0 && number <= 7) pty = number;
  }
  if (temp == -9999 || !sky || pty < 0) return false;
  out.temp10 = temp; out.sky = sky; out.pty = pty;
  out.forecastHHMM = slot.substring(8).toInt();
  out.weatherFetched = now;
  return true;
}

bool fetchAir(BirdData &out) {
  String url = "https://apis.data.go.kr/B552584/ArpltnInforInqireSvc/getMsrstnAcctoRltmMesureDnsty?serviceKey=";
  url += encodeURL(AIR_KEY);
  url += "&returnType=json&numOfRows=1&pageNo=1&dataTerm=DAILY&ver=1.3&stationName=";
  url += encodeURL(AIR_STATION);
  JsonDocument doc, filter;
  filter["response"]["header"]["resultCode"] = true;
  JsonObject f = filter["response"]["body"]["items"][0].to<JsonObject>();
  f["pm10Value"] = true; f["pm25Value"] = true; f["dataTime"] = true;
  if (!getJSON(url, doc, filter)) return false;
  JsonObject item = doc["response"]["body"]["items"][0];
  if (item.isNull()) return false;
  int p10 = -1, p25 = -1;
  parseNumber(item["pm10Value"] | "", p10);
  parseNumber(item["pm25Value"] | "", p25);
  tm t = {}; t.tm_isdst = -1;
  const char *stamp = item["dataTime"] | "";
  if (!strptime(stamp, "%Y-%m-%d %H:%M", &t)) return false;
  time_t observed = mktime(&t), now = time(nullptr);
  if (observed > now + 300 || observed < now - 24 * 3600) return false;
  // Missing pollutant values replace old values with -1, never with zero.
  out.pm10 = p10; out.pm25 = p25; out.airObserved = observed;
  return true;
}

void networkTask(void *) {
  WiFi.mode(WIFI_STA);
  WiFi.setAutoReconnect(true);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  configTzTime("KST-9", "pool.ntp.org", "time.google.com");
  uint32_t lastAttempt = 0, retryInterval = 30000;
  bool first = true;
  for (;;) {
    if (WiFi.status() == WL_CONNECTED && time(nullptr) > 1700000000 &&
        (first || uint32_t(millis() - lastAttempt) >= retryInterval)) {
      first = false; lastAttempt = millis();
      BirdData next;
      xSemaphoreTake(dataMutex, portMAX_DELAY); next = sharedData; xSemaphoreGive(dataMutex);
      bool weatherOK = fetchWeather(next);
      bool airOK = fetchAir(next);
      xSemaphoreTake(dataMutex, portMAX_DELAY); sharedData = next; xSemaphoreGive(dataMutex);
      Serial.printf("API weather=%s air=%s\n", weatherOK ? "OK" : "FAIL", airOK ? "OK" : "FAIL");
      retryInterval = (weatherOK && airOK) ? API_INTERVAL_MS : 60000;
    }
    vTaskDelay(pdMS_TO_TICKS(500));
  }
}

void servoAngle(int pin, int angle) {
  // 1000..2000 us is a conservative pulse range; verify with your servo.
  int us = map(constrain(angle, 0, 180), 0, 180, 1000, 2000);
  ledcWrite(pin, uint32_t(us) * 16383UL / 20000UL);
}

BirdData demoData() {
  BirdData d;
  const int phase = (millis() / 8000) % 4;
  d.temp10 = 230; d.sky = 1; d.pty = 0; d.pm10 = 20; d.pm25 = 10;
  if (phase == 1) { d.temp10 = 195; d.sky = 4; d.pty = 1; }
  if (phase == 2) { d.sky = 3; d.pm10 = 100; d.pm25 = 45; }
  if (phase == 3) { d.sky = 4; d.pty = 1; d.pm10 = 100; d.pm25 = 45; }
  d.forecastHHMM = 1200;
  return d;
}

void setup() {
  Serial.begin(115200);
  screenLink.begin(9600, SERIAL_8N1, -1, TX_PIN);
  pixels.begin(); pixels.setBrightness(PIXEL_BRIGHTNESS); pixels.clear(); pixels.show();
  if (ENABLE_SERVOS) {
    bool left = ledcAttach(LEFT_PIN, 50, 14);
    bool right = ledcAttach(RIGHT_PIN, 50, 14);
    servoReady = left && right;
    if (left) servoAngle(LEFT_PIN, LEFT_CENTER);
    if (right) servoAngle(RIGHT_PIN, RIGHT_CENTER);
    if (!servoReady) Serial.println("Servo PWM setup failed");
  }
  dataMutex = xSemaphoreCreateMutex();
  if (!dataMutex) { Serial.println("Mutex allocation failed"); while (true) delay(1000); }
  if (!DEMO_MODE && xTaskCreate(networkTask, "API", 12288, nullptr, 1, nullptr) != pdPASS)
    Serial.println("API task allocation failed");
}

void loop() {
  BirdData d;
  if (DEMO_MODE) d = demoData();
  else { xSemaphoreTake(dataMutex, portMAX_DELAY); d = sharedData; xSemaphoreGive(dataMutex); }
  time_t now = time(nullptr);
  long weatherAge = DEMO_MODE ? 0 : (d.weatherFetched ? max(0L, long(now - d.weatherFetched)) : -1);
  long airAge = DEMO_MODE ? 0 : (d.airObserved ? max(0L, long(now - d.airObserved)) : -1);
  bool weatherValid = weatherAge >= 0 && weatherAge <= 1800;
  bool airValid = airAge >= 0 && airAge <= 10800;
  bool badAir = airValid && (d.pm10 >= 81 || d.pm25 >= 36);
  static uint32_t lastServo = 0, lastSend = 0, lastColor = 0xFFFFFFFF;
  if (servoReady && uint32_t(millis() - lastServo) >= 20) {
    lastServo = millis();
    // Two seconds of flapping followed by three seconds of rest.
    int offset = 0;
    uint32_t phase = millis() % 5000;
    if (badAir && phase < 2000) offset = lround(WING_AMPLITUDE * sinf(phase * 2 * PI / 1000));
    servoAngle(LEFT_PIN, LEFT_CENTER + offset);
    servoAngle(RIGHT_PIN, RIGHT_CENTER - offset);
  }
  uint32_t color = !weatherValid ? pixels.Color(40, 0, 40) :
    d.pty > 0 ? pixels.Color(0, 0, 255) :
    d.sky == 1 ? pixels.Color(255, 0, 0) : pixels.Color(100, 100, 100);
  if (color != lastColor) {
    lastColor = color; pixels.fill(color); pixels.show();
  }
  if (uint32_t(millis() - lastSend) >= 1000) {
    lastSend = millis();
    screenLink.printf("W,1,%d,%d,%d,%d,%d,%d,%ld,%ld,%d\n",
      DEMO_MODE ? 1 : 0, d.temp10, d.sky, d.pty, d.pm10, d.pm25,
      weatherAge, airAge, d.forecastHHMM);
  }
  delay(5);
}
