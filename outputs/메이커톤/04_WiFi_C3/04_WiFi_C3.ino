#include <WiFi.h>
#include <time.h>
#include "Clock.h"
WeatherClock weatherClock;
#if __has_include("Secrets.h")
#include "Secrets.h"
#else
constexpr char LOCAL_WIFI_SSID[] = "YOUR_WIFI";
constexpr char LOCAL_WIFI_PASSWORD[] = "YOUR_PASSWORD";
#endif
const char *SSID = LOCAL_WIFI_SSID;
const char *PASSWORD = LOCAL_WIFI_PASSWORD;
void setup() {
  Serial.begin(115200); delay(1000);
  WiFi.mode(WIFI_STA);
  WiFi.onEvent([](WiFiEvent_t, WiFiEventInfo_t info) {
    Serial.printf("Wi-Fi disconnected: reason=%u\n", info.wifi_sta_disconnected.reason);
  }, ARDUINO_EVENT_WIFI_STA_DISCONNECTED);
  Serial.println("Scanning for configured 2.4GHz hotspot...");
  int count = WiFi.scanNetworks();
  bool found = false;
  for (int i = 0; i < count; i++) {
    if (WiFi.SSID(i) == SSID) {
      found = true;
      Serial.printf("Configured hotspot FOUND: channel=%d RSSI=%d security=%d\n",
        WiFi.channel(i), WiFi.RSSI(i), int(WiFi.encryptionType(i)));
    }
  }
  if (!found) Serial.println("Configured hotspot NOT FOUND in 2.4GHz scan");
  WiFi.scanDelete();
  WiFi.setAutoReconnect(true); WiFi.begin(SSID,PASSWORD);
  weatherClock.begin();
  Serial.println("Connecting to 2.4 GHz Wi-Fi...");
}
void loop() {
  weatherClock.tick();
  if (WiFi.status() != WL_CONNECTED) Serial.println("Wi-Fi not connected: check SSID/password/2.4GHz");
  else {
    Serial.print("IP: "); Serial.print(WiFi.localIP());
    Serial.printf("  RSSI: %d dBm\n", WiFi.RSSI());
    time_t now = time(nullptr); tm t;
    if (now > 1700000000 && localtime_r(&now,&t)) {
      char stamp[32]; strftime(stamp,sizeof(stamp),"%Y-%m-%d %H:%M:%S KST",&t);
      Serial.println(stamp);
    } else Serial.println("Wi-Fi OK, waiting for internet time (NTP)");
  }
  delay(3000);
}
