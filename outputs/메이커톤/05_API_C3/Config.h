#pragma once
constexpr char WIFI_SSID[] = "YOUR_WIFI";
constexpr char WIFI_PASSWORD[] = "YOUR_PASSWORD";
// Paste data.go.kr DECODING keys here, not URL-encoded keys.
constexpr char KMA_KEY[] = "YOUR_DECODING_KEY";
constexpr char AIR_KEY[] = "YOUR_DECODING_KEY";
constexpr int KMA_NX = 59;  // Im-dong, Buk-gu, Gwangju.
constexpr int KMA_NY = 74;
constexpr char AIR_STATION[] = "운암동";  // Exact AirKorea station name.
constexpr uint32_t API_INTERVAL_MS = 10UL * 60UL * 1000UL;
// Prototype default: encrypted HTTPS, but server identity is NOT verified.
// To verify the server, set false and paste its trusted PEM root CA below.
constexpr bool ALLOW_INSECURE_TLS = true;
constexpr char API_ROOT_CA[] = "";
