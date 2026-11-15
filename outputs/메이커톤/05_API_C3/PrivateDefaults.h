#pragma once
#if __has_include("Secrets.h")
#include "Secrets.h"
#else
constexpr char LOCAL_WIFI_SSID[] = "";
constexpr char LOCAL_WIFI_PASSWORD[] = "";
constexpr char LOCAL_KMA_KEY[] = "";
constexpr char LOCAL_AIR_KEY[] = "";
#endif
