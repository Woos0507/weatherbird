#pragma once
#include <time.h>
struct BirdData {
  int temp10 = -9999, sky = 0, pty = -1, pm10 = -1, pm25 = -1;
  time_t weatherFetched = 0, airObserved = 0;
  int forecastHHMM = -1;
};
