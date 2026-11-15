#pragma once
#include "PrivateDefaults.h"
constexpr const char *WIFI_SSID = LOCAL_WIFI_SSID;
constexpr const char *WIFI_PASSWORD = LOCAL_WIFI_PASSWORD;
constexpr const char *KMA_KEY = LOCAL_KMA_KEY;
constexpr const char *AIR_KEY = LOCAL_AIR_KEY;
constexpr int KMA_NX = 59;  // Im-dong, Buk-gu, Gwangju.
constexpr int KMA_NY = 74;
constexpr char AIR_STATION[] = "운암동";  // Exact AirKorea station name.
constexpr uint32_t API_INTERVAL_MS = 10UL * 60UL * 1000UL;
// Prototype default: encrypted HTTPS, but server identity is NOT verified.
// To verify the server, set false and paste its trusted PEM root CA below.
constexpr bool ALLOW_INSECURE_TLS = true;
constexpr char API_ROOT_CA[] = "";
