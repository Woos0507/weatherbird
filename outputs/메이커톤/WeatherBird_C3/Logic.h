#pragma once
#include <stdint.h>
#include <math.h>
inline bool ageFresh(long age, long limit) { return age >= 0 && age <= limit; }
inline bool highDust(int pm10, int pm25, long airAge) {
  return ageFresh(airAge, 10800) && (pm10 >= 81 || pm25 >= 36);
}
// 2 seconds of flapping, 3 seconds rest. Always within center +/- 15.
inline int wingTarget(int center, uint32_t elapsed, bool active, bool mirror, int amplitude) {
  if (amplitude < 0) amplitude = 0;
  if (amplitude > 15) amplitude = 15;
  uint32_t phase = elapsed % 5000;
  int offset = active && phase < 2000 ? lroundf(amplitude * sinf(phase * 6.28318530718f / 1000)) : 0;
  return center + (mirror ? -offset : offset);
}
