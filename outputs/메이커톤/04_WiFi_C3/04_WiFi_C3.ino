#include <WiFi.h>
#include <time.h>
const char *SSID = "YOUR_WIFI";
const char *PASSWORD = "YOUR_PASSWORD";
void setup() {
  Serial.begin(115200); delay(1000);
  WiFi.mode(WIFI_STA); WiFi.setAutoReconnect(true); WiFi.begin(SSID,PASSWORD);
  configTzTime("KST-9", "pool.ntp.org", "time.google.com");
  Serial.println("Connecting to 2.4 GHz Wi-Fi...");
}
void loop() {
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
