#pragma once
#include <Arduino.h>
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include <time.h>
#include <sys/time.h>

// NTP first; when UDP/123 is unavailable, bootstrap from an HTTPS Date header.
// HTTPS bootstrap skips certificate validation because the clock is not known yet.
// No Wi-Fi password or API key is sent in this request.
inline time_t weatherUtcEpoch(const tm &t) {
  int year = t.tm_year + 1900, month = t.tm_mon + 1;
  year -= month <= 2;
  int era = (year >= 0 ? year : year - 399) / 400;
  unsigned yoe = year - era * 400;
  unsigned doy = (153 * (month + (month > 2 ? -3 : 9)) + 2) / 5 + t.tm_mday - 1;
  unsigned doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
  int64_t days = int64_t(era) * 146097 + doe - 719468;
  return time_t(days * 86400 + t.tm_hour * 3600 + t.tm_min * 60 + t.tm_sec);
}

class WeatherClock {
  uint32_t connectedAt = 0, lastFallback = 0, lastNtp = 0;
  bool connected = false, triedFallback = false;
public:
  static bool ready() { return time(nullptr) >= 1704067200; }
  void begin() {
    configTzTime("KST-9", "time.google.com", "time.cloudflare.com", "pool.ntp.org");
    lastNtp = millis();
  }
  void tick() {
    if (WiFi.status() != WL_CONNECTED) { connected = false; return; }
    if (ready()) return;
    if (!connected) {
      connected = true; connectedAt = millis(); triedFallback = false;
      Serial.println("Clock: Wi-Fi connected; trying NTP for 15 seconds");
    }
    if (uint32_t(millis() - lastNtp) >= 300000) begin();
    if (uint32_t(millis() - connectedAt) < 15000) return;
    if (triedFallback && uint32_t(millis() - lastFallback) < 60000) return;
    triedFallback = true; lastFallback = millis();
    Serial.println("Clock: NTP pending; trying HTTPS server time...");
    if (!fromHTTPS()) Serial.println("Clock: HTTPS time failed; retry in 60 seconds");
  }
private:
  bool fromHTTPS() {
    WiFiClientSecure client;
    client.setInsecure();
    HTTPClient http;
    http.setConnectTimeout(5000); http.setTimeout(5000);
    http.useHTTP10(true);
    String url = "https://www.google.com/generate_204?weatherbird=" + String(millis());
    if (!http.begin(client,url)) return false;
    const char *headers[] = {"Date","Age"}; http.collectHeaders(headers,2);
    http.addHeader("Cache-Control","no-cache");
    int status = http.sendRequest("HEAD");
    String date = http.header("Date"), age = http.header("Age");
    http.end();
    if (status != 204 || date.isEmpty() || (!age.isEmpty() && age.toInt() > 60)) return false;
    tm parsed = {};
    char *end = strptime(date.c_str(),"%a, %d %b %Y %H:%M:%S GMT",&parsed);
    if (!end || *end) return false;
    // HTTP Date is UTC; never interpret it with mktime() in the KST timezone.
    time_t stamp = weatherUtcEpoch(parsed);
    if (stamp < 1704067200) return false;
    timeval tv = {}; tv.tv_sec = stamp;
    if (settimeofday(&tv,nullptr) != 0) return false;
    Serial.println("Clock: HTTPS time OK (NTP fallback)");
    return true;
  }
};
