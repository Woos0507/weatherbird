#include <Arduino.h>
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include <WebServer.h>
#include <Preferences.h>
#include <ArduinoJson.h>
#include <Adafruit_GFX.h>
#include <Adafruit_ST7735.h>
#include <Adafruit_NeoPixel.h>
#include <time.h>
#include "Clock.h"
WeatherClock weatherClock;
#include "Model.h"
#include "Logic.h"
#include "UserSettings.h"
#include "PrivateDefaults.h"
#include "Dashboard.h"

struct Settings {
  String ssid, password, kmaKey, airKey;
  String region = "광주 북구 임동", station = "운암동";
  int nx = 59, ny = 74, count = DEFAULT_PIXEL_COUNT, brightness = 25;
};
Settings settings;
Preferences storage;
WebServer server(80);
Adafruit_ST7735 tft(TFT_CS, TFT_DC, TFT_MOSI, TFT_SCK, TFT_RST);
Adafruit_NeoPixel pixels(DEFAULT_PIXEL_COUNT, PIXEL_PIN, NEO_GRB + NEO_KHZ800);
SemaphoreHandle_t stateMutex;
BirdData liveData;
bool demoMode = true, refreshRequested = true, servoReady = false;
bool apiTaskReady = false;
String networkMessage = "Waiting for Wi-Fi / clock";
uint32_t rebootAt = 0, minimumRefreshAt = 0, modeStarted = 0;
int currentLeft = LEFT_CENTER, currentRight = RIGHT_CENTER;

#include "Api.h"

void loadSettings() {
  storage.begin("weatherbird", false);
  JsonDocument doc;
  String saved = storage.getString("config", "{}");
  if (!deserializeJson(doc, saved)) {
    settings.ssid = doc["ssid"] | ""; settings.password = doc["password"] | "";
    settings.kmaKey = doc["kma"] | ""; settings.airKey = doc["air"] | "";
    settings.region = doc["region"] | "광주 북구 임동";
    settings.station = doc["station"] | "운암동";
    settings.nx = constrain(doc["nx"] | 59, 1, 149);
    settings.ny = constrain(doc["ny"] | 74, 1, 253);
    settings.count = constrain(doc["count"] | DEFAULT_PIXEL_COUNT, 1, 64);
    settings.brightness = constrain(doc["brightness"] | 25, 1, 64);
  }
  // Saved web settings take priority; empty values fall back to local Secrets.h.
  if (settings.ssid.isEmpty()) {
    settings.ssid = LOCAL_WIFI_SSID;
    settings.password = LOCAL_WIFI_PASSWORD;
  }
  if (settings.kmaKey.isEmpty()) settings.kmaKey = LOCAL_KMA_KEY;
  if (settings.airKey.isEmpty()) settings.airKey = LOCAL_AIR_KEY;
  demoMode = storage.getBool("demo", true);
}

void setNetworkMessage(const String &value) {
  xSemaphoreTake(stateMutex, portMAX_DELAY); networkMessage = value; xSemaphoreGive(stateMutex);
}

void apiTask(void *) {
  uint32_t lastAttempt = 0, interval = 60000;
  bool first = true;
  for (;;) {
    weatherClock.tick();
    bool demo, requested;
    xSemaphoreTake(stateMutex, portMAX_DELAY);
    demo = demoMode; requested = refreshRequested;
    xSemaphoreGive(stateMutex);
    if (!demo && WiFi.status() == WL_CONNECTED && time(nullptr) > 1700000000 &&
        (first || requested || uint32_t(millis() - lastAttempt) >= interval)) {
      first = false; lastAttempt = millis();
      xSemaphoreTake(stateMutex, portMAX_DELAY);
      refreshRequested = false;
      BirdData next = liveData;
      xSemaphoreGive(stateMutex);
      if (settings.kmaKey.isEmpty() || settings.airKey.isEmpty()) {
        setNetworkMessage("Set BOTH API keys in web settings"); interval = 60000;
      } else {
        setNetworkMessage("Fetching weather and air...");
        bool w = fetchWeather(next), a = fetchAir(next);
        xSemaphoreTake(stateMutex, portMAX_DELAY); liveData = next; xSemaphoreGive(stateMutex);
        setNetworkMessage(String("Weather ") + (w ? "OK" : "FAIL") + " / Air " + (a ? "OK" : "FAIL"));
        Serial.printf("API: weather=%s air=%s\n", w ? "OK" : "FAIL", a ? "OK" : "FAIL");
        interval = w && a ? API_INTERVAL_MS : 60000;
      }
    }
    vTaskDelay(pdMS_TO_TICKS(500));
  }
}

BirdData getDisplayData(bool &demo) {
  BirdData d;
  xSemaphoreTake(stateMutex, portMAX_DELAY); demo = demoMode; d = liveData; xSemaphoreGive(stateMutex);
  if (demo) {
    int phase = ((millis() - modeStarted) / 8000) % 4;
    d.temp10 = phase == 1 ? 195 : 230; d.sky = phase == 0 ? 1 : phase == 2 ? 3 : 4;
    d.pty = phase == 1 || phase == 3 ? 1 : 0;
    d.pm10 = phase >= 2 ? 100 : 20; d.pm25 = phase >= 2 ? 45 : 10;
    d.forecastHHMM = 1200;
  }
  return d;
}

long dataAge(time_t stamp, bool demo) {
  if (demo) return 0;
  time_t now = time(nullptr);
  if (!stamp || now < 1700000000) return -1;
  return max(0L, long(now - stamp));
}

const char *weatherLabel(const BirdData &d, long age) {
  if (!ageFresh(age, 1800)) return "NO DATA";
  if (d.pty == 3 || d.pty == 7) return "SNOW";
  if (d.pty > 0) return "RAIN / PRECIP";
  return d.sky == 1 ? "CLEAR" : "CLOUDY";
}

void servoAngle(int pin, int angle, int center) {
  // Both mechanical command limits and pulse limits are enforced here.
  angle = constrain(angle, center - 15, center + 15);
  uint32_t us = map(angle, 0, 180, 1000, 2000);
  ledcWrite(pin, us * 16383UL / 20000UL);
}

void updateOutputs(const BirdData &d, bool demo) {
  long wAge = dataAge(d.weatherFetched, demo), aAge = dataAge(d.airObserved, demo);
  bool bad = highDust(d.pm10, d.pm25, aAge);
  static uint32_t motionStarted = 0, lastServo = 0, lastColor = 0xFFFFFFFF;
  static bool wasBad = false;
  if (bad && !wasBad) motionStarted = millis();
  wasBad = bad;
  if (servoReady && uint32_t(millis() - lastServo) >= 20) {
    lastServo = millis();
    int left = wingTarget(LEFT_CENTER, millis() - motionStarted, bad, false, WING_AMPLITUDE);
    int right = wingTarget(RIGHT_CENTER, millis() - motionStarted, bad, true, WING_AMPLITUDE);
    // Slew at most one command degree per tick when starting/stopping.
    currentLeft += (left > currentLeft) - (left < currentLeft);
    currentRight += (right > currentRight) - (right < currentRight);
    if (SERVO_COUNT >= 1) servoAngle(LEFT_PIN, currentLeft, LEFT_CENTER);
    if (SERVO_COUNT >= 2) servoAngle(RIGHT_PIN, currentRight, RIGHT_CENTER);
  }
  uint32_t color = !ageFresh(wAge, 1800) ? pixels.Color(40,0,40) :
    d.pty > 0 ? pixels.Color(0,0,255) :
    d.sky == 1 ? pixels.Color(255,0,0) : pixels.Color(100,100,100);
  if (lastColor != color) { lastColor = color; pixels.fill(color); pixels.show(); }
}

void drawTFT(const BirdData &d, bool demo) {
  long wa = dataAge(d.weatherFetched, demo), aa = dataAge(d.airObserved, demo);
  bool w = ageFresh(wa,1800), a = ageFresh(aa,10800);
  tft.fillScreen(ST77XX_BLACK); tft.setTextWrap(false); tft.setTextSize(1);
  tft.setTextColor(ST77XX_CYAN); tft.setCursor(4,3); tft.print("WEATHERBIRD");
  tft.setCursor(4,16); tft.setTextColor(demo ? ST77XX_YELLOW : ST77XX_GREEN);
  tft.print(demo ? "DEMO / TEST DATA" : "LIVE / API DATA");
  tft.setTextColor(ST77XX_WHITE); tft.setTextSize(2); tft.setCursor(4,32);
  if (w && d.temp10 != -9999) tft.print(d.temp10 / 10.0,1); else tft.print("--");
  tft.print(" C");
  tft.setTextSize(1); tft.setCursor(4,54); tft.print(weatherLabel(d,wa));
  tft.setCursor(4,68); tft.print("PM10 "); if (a && d.pm10 >= 0) tft.print(d.pm10); else tft.print("--");
  tft.print("  PM2.5 "); if (a && d.pm25 >= 0) tft.print(d.pm25); else tft.print("--");
  tft.setCursor(4,82);
  if (highDust(d.pm10,d.pm25,aa)) {
    tft.setTextColor(ST77XX_RED);
    tft.print(servoReady ? "HIGH DUST / FLAPPING" : "HIGH DUST / SERVO OFF");
  }
  else if (!a || (d.pm10 < 0 && d.pm25 < 0)) tft.print("AIR: NO FRESH DATA");
  else if (d.pm10 < 0 || d.pm25 < 0) tft.print("AIR: PARTIAL DATA");
  else tft.print("AIR: BELOW TRIGGER");
  tft.setTextColor(ST77XX_WHITE); tft.setCursor(4,96); tft.print("FCST ");
  if (w && d.forecastHHMM >= 0) {
    char stamp[6]; snprintf(stamp,sizeof(stamp),"%02d:%02d",d.forecastHHMM/100,d.forecastHHMM%100); tft.print(stamp);
  } else tft.print("--:--");
  tft.print(" AIR "); if (aa >= 0) { tft.print(aa/60); tft.print("m"); } else tft.print("--");
  tft.setCursor(4,112);
  tft.print(WiFi.status() == WL_CONNECTED ? WiFi.localIP().toString() : WiFi.softAPIP().toString());
}

bool authorize() {
  if (!server.authenticate(WEB_USER,WEB_PASSWORD)) { server.requestAuthentication(); return false; }
  if (server.method() == HTTP_POST && server.hasHeader("Origin") &&
      server.header("Origin") != String("http://") + server.hostHeader()) {
    server.send(403,"text/plain","Origin rejected"); return false;
  }
  server.sendHeader("Cache-Control","no-store");
  return true;
}

void replyJSON(JsonDocument &doc) { String body; serializeJson(doc,body); server.send(200,"application/json",body); }
void okay() { server.send(200,"application/json","{\"ok\":true}"); }

void handleStatus() {
  if (!authorize()) return;
  bool demo; BirdData d = getDisplayData(demo);
  long wa = dataAge(d.weatherFetched,demo), aa = dataAge(d.airObserved,demo);
  JsonDocument doc;
  doc["demo"] = demo; doc["connected"] = WiFi.status() == WL_CONNECTED;
  doc["ip"] = WiFi.status() == WL_CONNECTED ? WiFi.localIP().toString() : WiFi.softAPIP().toString();
  doc["region"] = settings.region; doc["weather"] = weatherLabel(d,wa);
  doc["temp"] = nullptr; if (ageFresh(wa,1800) && d.temp10 != -9999) doc["temp"] = d.temp10/10.0;
  doc["pm10"] = nullptr; doc["pm25"] = nullptr;
  if (ageFresh(aa,10800) && d.pm10 >= 0) doc["pm10"] = d.pm10;
  if (ageFresh(aa,10800) && d.pm25 >= 0) doc["pm25"] = d.pm25;
  doc["badAir"] = highDust(d.pm10,d.pm25,aa); doc["servoReady"] = servoReady;
  doc["airAge"] = aa; doc["weatherAge"] = wa;
  char stamp[6] = "--:--";
  if (ageFresh(wa,1800) && d.forecastHHMM >= 0)
    snprintf(stamp,sizeof(stamp),"%02d:%02d",d.forecastHHMM/100,d.forecastHHMM%100);
  doc["forecast"] = stamp;
  xSemaphoreTake(stateMutex,portMAX_DELAY); String message = networkMessage; xSemaphoreGive(stateMutex);
  doc["message"] = demo ? "DEMO: simulated data" : message;
  replyJSON(doc);
}

void getSettings() {
  if (!authorize()) return;
  JsonDocument doc;
  doc["ssid"] = settings.ssid; doc["region"] = settings.region; doc["station"] = settings.station;
  doc["nx"] = settings.nx; doc["ny"] = settings.ny;
  doc["count"] = settings.count; doc["brightness"] = settings.brightness;
  doc["hasKma"] = !settings.kmaKey.isEmpty(); doc["hasAir"] = !settings.airKey.isEmpty();
  replyJSON(doc); // Passwords and API keys are never returned.
}

bool integerArgument(const char *name, int minimum, int maximum, int &value) {
  String raw = server.arg(name); char *end;
  long n = strtol(raw.c_str(),&end,10);
  if (raw.isEmpty() || *end || n < minimum || n > maximum) return false;
  value = n; return true;
}

void saveSettings() {
  if (!authorize()) return;
  int nx,ny,count,brightness;
  if (server.arg("ssid").length() > 32 || server.arg("password").length() > 63 ||
      server.arg("kma").length() > 256 || server.arg("air").length() > 256 ||
      !server.arg("region").length() || server.arg("region").length() > 60 ||
      !server.arg("station").length() || server.arg("station").length() > 60 ||
      !integerArgument("nx",1,149,nx) || !integerArgument("ny",1,253,ny) ||
      !integerArgument("count",1,64,count) || !integerArgument("brightness",1,64,brightness)) {
    server.send(400,"text/plain; charset=utf-8","입력값 길이와 숫자 범위를 확인하세요."); return;
  }
  JsonDocument doc;
  doc["ssid"] = server.arg("ssid");
  doc["password"] = server.arg("password").isEmpty() ? settings.password : server.arg("password");
  doc["kma"] = server.arg("kma").isEmpty() ? settings.kmaKey : server.arg("kma");
  doc["air"] = server.arg("air").isEmpty() ? settings.airKey : server.arg("air");
  doc["region"] = server.arg("region"); doc["station"] = server.arg("station");
  doc["nx"] = nx; doc["ny"] = ny; doc["count"] = count; doc["brightness"] = brightness;
  String body; serializeJson(doc,body);
  if (storage.putString("config",body) != body.length()) { server.send(500,"text/plain","Save failed"); return; }
  okay(); rebootAt = millis() + 1000;
}

void startWeb() {
  const char *headers[] = {"Origin"}; server.collectHeaders(headers,1);
  server.on("/",HTTP_GET,[](){ if (authorize()) server.send_P(200,"text/html; charset=utf-8",DASHBOARD); });
  server.on("/api/status",HTTP_GET,handleStatus);
  server.on("/api/settings",HTTP_GET,getSettings);
  server.on("/api/settings",HTTP_POST,saveSettings);
  server.on("/api/mode",HTTP_POST,[](){
    if (!authorize()) return;
    String mode = server.arg("mode");
    if (mode != "demo" && mode != "live") { server.send(400,"text/plain","Use demo or live"); return; }
    if (mode == "live" && (!apiTaskReady || settings.kmaKey.isEmpty() || settings.airKey.isEmpty())) {
      server.send(400,"text/plain; charset=utf-8","API 작업과 두 인증키 설정을 확인하세요."); return;
    }
    bool demo = mode == "demo";
    if (!storage.putBool("demo",demo)) { server.send(500,"text/plain","Mode save failed"); return; }
    xSemaphoreTake(stateMutex,portMAX_DELAY); demoMode = demo; refreshRequested = true; xSemaphoreGive(stateMutex);
    modeStarted = millis(); okay();
  });
  server.on("/api/refresh",HTTP_POST,[](){
    if (!authorize()) return;
    if (minimumRefreshAt && int32_t(millis() - minimumRefreshAt) < 0) {
      server.send(429,"text/plain; charset=utf-8","재조회는 1분에 한 번 가능합니다."); return;
    }
    minimumRefreshAt = millis() + 60000;
    xSemaphoreTake(stateMutex,portMAX_DELAY); refreshRequested = true; xSemaphoreGive(stateMutex); okay();
  });
  server.onNotFound([](){server.send(404,"text/plain","Not found");});
  server.begin();
}

void setup() {
  Serial.begin(115200); delay(1500);
  loadSettings();
  stateMutex = xSemaphoreCreateMutex();
  if (!stateMutex) { Serial.println("State allocation failed"); while (true) delay(1000); }
  tft.initR(TFT_INIT); tft.setRotation(1); tft.fillScreen(ST77XX_BLACK);
  pixels.updateLength(settings.count); pixels.begin(); pixels.setBrightness(settings.brightness);
  pixels.clear(); pixels.show();
  bool left = SERVO_COUNT < 1 || ledcAttach(LEFT_PIN,50,14);
  bool right = SERVO_COUNT < 2 || ledcAttach(RIGHT_PIN,50,14);
  servoReady = SERVO_COUNT > 0 && left && right;
  if (SERVO_COUNT >= 1 && left) servoAngle(LEFT_PIN,LEFT_CENTER,LEFT_CENTER);
  if (SERVO_COUNT >= 2 && right) servoAngle(RIGHT_PIN,RIGHT_CENTER,RIGHT_CENTER);
  WiFi.setHostname("weatherbird"); WiFi.mode(WIFI_AP_STA);
  String suffix = WiFi.macAddress(); suffix.replace(":","");
  String apName = "WeatherBird-" + suffix.substring(suffix.length()-4);
  WiFi.softAP(apName.c_str(),AP_PASSWORD);
  WiFi.setAutoReconnect(true);
  if (!settings.ssid.isEmpty()) WiFi.begin(settings.ssid.c_str(),settings.password.c_str());
  weatherClock.begin();
  startWeb();
  apiTaskReady = xTaskCreate(apiTask,"weather-api",12288,nullptr,1,nullptr) == pdPASS;
  if (!apiTaskReady) setNetworkMessage("API task allocation failed");
  Serial.println("WeatherBird / ESP32-C3 only");
  Serial.print("Setup Wi-Fi: "); Serial.println(apName);
  Serial.println("Setup URL: http://192.168.4.1 / credentials: UserSettings.h");
  Serial.printf("Servo command limits: L %d..%d / R %d..%d\n",LEFT_CENTER-15,LEFT_CENTER+15,RIGHT_CENTER-15,RIGHT_CENTER+15);
}

void loop() {
  server.handleClient();
  bool demo; BirdData d = getDisplayData(demo);
  updateOutputs(d,demo);
  static uint32_t lastDraw = 0, lastLog = 0;
  if (uint32_t(millis() - lastDraw) >= 1000) { lastDraw = millis(); drawTFT(d,demo); }
  if (uint32_t(millis() - lastLog) >= 5000) {
    lastLog = millis(); Serial.printf("Mode=%s, L=%d R=%d, WiFi=%s, IP=%s\n",demo?"DEMO":"LIVE",
      currentLeft,currentRight,WiFi.status()==WL_CONNECTED?"OK":"WAIT",WiFi.localIP().toString().c_str());
  }
  if (rebootAt && int32_t(millis() - rebootAt) >= 0) {
    if (SERVO_COUNT >= 1) servoAngle(LEFT_PIN,LEFT_CENTER,LEFT_CENTER);
    if (SERVO_COUNT >= 2) servoAngle(RIGHT_PIN,RIGHT_CENTER,RIGHT_CENTER);
    pixels.clear(); pixels.show(); delay(100); ESP.restart();
  }
  delay(2);
}
