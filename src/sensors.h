#pragma once

#include <Arduino.h>

struct Readings {
    uint32_t uptimeS = 0;
    float frontC = NAN;
    float backC = NAN;
    float humidity = NAN;
    float pressureHpa = NAN;
};

void beginSensors();
bool pollSensors(Readings &sample);
void showReadings(const Readings &sample, const String &networkAddress);
