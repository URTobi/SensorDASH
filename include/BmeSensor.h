#pragma once
#include <Adafruit_BME280.h>
#include "Measurements.h"

class BmeSensor {
public:
    // Wire muss bereits mit den Board-Pins gestartet worden sein.
    bool begin();
    Measurements read();
private:
    Adafruit_BME280 bme_;
    bool ready_ = false;
    uint8_t address_ = 0;
    uint32_t lastTryMs_ = 0;
};
