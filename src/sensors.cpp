#include "sensors.h"
#include "config.h"
#include "mock_feeds.h"
#include <Adafruit_BMP085.h>
#include <Adafruit_SSD1306.h>
#include <DallasTemperature.h>
#include <DHTesp.h>
#include <Wire.h>
#include <esp_timer.h>

namespace {
OneWire frontWire(FRONT_PIN), backWire(BACK_PIN);
DallasTemperature front(&frontWire), back(&backWire);
Adafruit_SSD1306 screen(128, 64, &Wire, -1);
Adafruit_BMP085 barometer;
DHTesp dht;
bool hasScreen, hasBarometer, converting;
uint32_t conversionStart;

bool responds(uint8_t address) {
    Wire.beginTransmission(address);
    return Wire.endTransmission() == 0;
}

void startConversion() {
    front.requestTemperatures();
    back.requestTemperatures();
    conversionStart = millis();
    converting = true;
}

float temperature(DallasTemperature &probe) {
    DeviceAddress address;
    uint8_t scratchpad[9];
    if (!probe.getAddress(address, 0) || address[0] != DS18B20MODEL ||
        !probe.isConnected(address, scratchpad)) return NAN;
    // Decode the CRC-checked register: the library's float API also uses -55 C as a fault.
    constexpr uint16_t resolutionMasks[] = {0xfff8, 0xfffc, 0xfffe, 0xffff};
    const uint16_t resolution = (scratchpad[4] >> 5) & 3;
    const uint16_t raw = (scratchpad[1] << 8) | scratchpad[0];
    const float value = static_cast<int16_t>(raw & resolutionMasks[resolution]) / 16.0f;
    return value >= -55 && value <= 125 ? value : NAN;
}

void printValue(const char *label, float value, const char *unit) {
    screen.print(label);
    if (isfinite(value)) {
        screen.print(value, 1);
        screen.println(unit);
    } else {
        screen.println("--");
    }
}
}

void beginSensors() {
    Wire.begin(SDA_PIN, SCL_PIN);
    Wire.setTimeOut(30);
    hasScreen = responds(OLED_ADDRESS) &&
                screen.begin(SSD1306_SWITCHCAPVCC, OLED_ADDRESS, false, false);
    hasBarometer = responds(0x77) && barometer.begin(BMP085_STANDARD);
    dht.setup(DHT_PIN, DHTesp::DHT22);
    front.begin();
    back.begin();
    front.setWaitForConversion(false);
    back.setWaitForConversion(false);
    startConversion();
}

bool pollSensors(Readings &sample) {
    uint32_t elapsed = millis() - conversionStart;
    if (!converting) {
        if (elapsed >= 5000) startConversion();
        return false;
    }
    if (elapsed < 750) return false;
    converting = false;
    sample.frontC = temperature(front);
    sample.backC = temperature(back);
    const float humidity = dht.getHumidity();
    sample.humidity = humidity >= 0 && humidity <= 100 ? humidity : NAN;
    sample.pressureHpa = NAN;
    if (hasBarometer && responds(0x77)) {
        const float hpa = barometer.readPressure() / 100.0f;
        if (hpa >= 300 && hpa <= 1100) sample.pressureHpa = hpa;
    }
    sample.uptimeS = esp_timer_get_time() / 1000000;
    return true;
}

void showReadings(const Readings &sample, const String &networkAddress) {
    if (!hasScreen) return;
    screen.clearDisplay();
    screen.setTextSize(1);
    screen.setTextColor(SSD1306_WHITE);
    screen.setCursor(0, 0);
    screen.println("GDYNIA / ESP32");
    screen.println();
    printValue("Przod: ", sample.frontC, " C");
    printValue("Tyl:   ", sample.backC, " C");
    printValue("Wilg.: ", sample.humidity, " %");
    printValue("Cisn.: ", sample.pressureHpa, " hPa");
    screen.printf("Demo: %s\n", mock::conditions);
    screen.print(networkAddress);
    screen.display();
}
