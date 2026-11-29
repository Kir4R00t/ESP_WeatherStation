#pragma once

#include <stdint.h>

#if defined(STATION_WOKWI)
constexpr char WIFI_SSID[] = "Wokwi-GUEST";
constexpr char WIFI_PASSWORD[] = "";
#elif __has_include("wifi_secrets.h")
#include "wifi_secrets.h"
#else
constexpr char WIFI_SSID[] = "";
constexpr char WIFI_PASSWORD[] = "";
#endif

constexpr char AP_SSID[] = "Stacja-ESP32";
constexpr char AP_PASSWORD[] = "pogoda32";
constexpr uint8_t FRONT_PIN = 25;
constexpr uint8_t BACK_PIN = 26;
constexpr uint8_t DHT_PIN = 27;
constexpr uint8_t SDA_PIN = 21;
constexpr uint8_t SCL_PIN = 22;
constexpr uint8_t OLED_ADDRESS = 0x3c;
