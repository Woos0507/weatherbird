#pragma once
// Verified working TFT wiring (the successful 03 test), not the earlier remap.
constexpr int TFT_SCK = 0, TFT_MOSI = 3, TFT_CS = 7, TFT_DC = 10, TFT_RST = 1;
constexpr int LEFT_PIN = 4, RIGHT_PIN = 5, PIXEL_PIN = 6;
constexpr int SERVO_COUNT = 0; // Motor power fault under investigation; set 1 or 2 after fixing it.
constexpr int LEFT_CENTER = 90, RIGHT_CENTER = 90;
constexpr int WING_AMPLITUDE = 15;
constexpr int PIXEL_COUNT = 12; // CJMCU-2812B-12
constexpr int PIXEL_BRIGHTNESS = 25;
constexpr bool ENABLE_PIXELS = true;
static_assert(SERVO_COUNT >= 0 && SERVO_COUNT <= 2, "SERVO_COUNT: 0..2");
static_assert(WING_AMPLITUDE >= 0 && WING_AMPLITUDE <= 15, "Limit: +/-15 degrees");
static_assert(LEFT_CENTER >= 15 && LEFT_CENTER <= 165, "Left center out of range");
static_assert(RIGHT_CENTER >= 15 && RIGHT_CENTER <= 165, "Right center out of range");

constexpr uint32_t SCREEN_INTERVAL_MS = 7000;
