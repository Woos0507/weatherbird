#pragma once
// ESP32-C3 Super Mini, Espressif Arduino core 3.x.
constexpr int TFT_SCK = 0, TFT_MOSI = 3, TFT_CS = 7, TFT_DC = 10, TFT_RST = 1;
constexpr int LEFT_PIN = 4, RIGHT_PIN = 5, PIXEL_PIN = 6;
constexpr int SERVO_COUNT = 2; // Use 1 when testing just the GPIO4 servo.
constexpr int LEFT_CENTER = 90, RIGHT_CENTER = 90;
constexpr int WING_AMPLITUDE = 15; // Hard upper bound enforced in Logic.h too.
constexpr int DEFAULT_PIXEL_COUNT = 12; // Change here or in the web settings.
constexpr uint8_t TFT_INIT = INITR_BLACKTAB;
constexpr char AP_PASSWORD[] = "weatherbird15";
constexpr char WEB_USER[] = "admin";
constexpr char WEB_PASSWORD[] = "birdsetup15";
constexpr uint32_t API_INTERVAL_MS = 10UL * 60UL * 1000UL;
// Prototype HTTPS only: server certificate verification is skipped by default.
// For continued operation, install the API server's trusted PEM root CA.
constexpr bool ALLOW_INSECURE_TLS = true;
constexpr char API_ROOT_CA[] = "";
static_assert(SERVO_COUNT >= 0 && SERVO_COUNT <= 2, "SERVO_COUNT: 0..2");
static_assert(LEFT_CENTER >= 15 && LEFT_CENTER <= 165, "Invalid left center");
static_assert(RIGHT_CENTER >= 15 && RIGHT_CENTER <= 165, "Invalid right center");
static_assert(WING_AMPLITUDE >= 0 && WING_AMPLITUDE <= 15, "Maximum amplitude: 15");
