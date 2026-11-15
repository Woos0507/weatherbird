#include <Arduino.h>
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>
#include <time.h>
#include "Clock.h"
WeatherClock weatherClock;
#include <math.h>
#include "Config.h"
struct BirdData {
  int temp10 = -9999, sky = 0, pty = -1, pm10 = -1, pm25 = -1;
  time_t weatherFetched = 0, airObserved = 0;
  int forecastHHMM = -1;
};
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


void setup() {
  Serial.begin(115200); delay(1000);
  WiFi.mode(WIFI_STA); WiFi.setAutoReconnect(true); WiFi.begin(WIFI_SSID,WIFI_PASSWORD);
  weatherClock.begin();
  Serial.println("API TEST: Im-dong grid 59,74 / Unam-dong air station");
  Serial.println("Set Wi-Fi and BOTH data.go.kr DECODING keys in Config.h");
}
void loop() {
  weatherClock.tick();
  static uint32_t lastPoll = 0, interval = 60000;
  static bool first = true;
  if (WiFi.status()!=WL_CONNECTED || time(nullptr)<1700000000) {
    Serial.println("Waiting for Wi-Fi / NTP..."); delay(3000); return;
  }
  if (!first && uint32_t(millis()-lastPoll)<interval) { delay(100); return; }
  first=false; lastPoll=millis();
  BirdData d;
  bool w=fetchWeather(d), a=fetchAir(d);
  Serial.printf("WEATHER %s | AIR %s\n",w?"OK":"FAIL",a?"OK":"FAIL");
  if(w) Serial.printf("Forecast %04d / Temp %.1f C / SKY %d / PTY %d\n",d.forecastHHMM,d.temp10/10.0,d.sky,d.pty);
  if(a) {
    Serial.printf("PM10=%d PM2.5=%d ug/m3 (-1 = missing)\n",d.pm10,d.pm25);
    Serial.printf("Air observation age: %ld minutes\n",long(time(nullptr)-d.airObserved)/60);
  }
  interval = w && a ? API_INTERVAL_MS : 60000;
}
