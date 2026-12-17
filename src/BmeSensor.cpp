#include <Arduino.h>
#include <Wire.h>
#include "BmeSensor.h"

bool BmeSensor::begin() {
    lastTryMs_ = millis();
    address_ = 0x76;
    ready_ = bme_.begin(address_, &Wire);
    if (!ready_) {
        address_ = 0x77;
        ready_ = bme_.begin(address_, &Wire);
    }
    if (ready_) {
        bme_.setSampling(Adafruit_BME280::MODE_FORCED,
                         Adafruit_BME280::SAMPLING_X2,
                         Adafruit_BME280::SAMPLING_X4,
                         Adafruit_BME280::SAMPLING_X2,
                         Adafruit_BME280::FILTER_OFF,
                         Adafruit_BME280::STANDBY_MS_500);
        Serial.printf("BME280 erkannt: 0x%02X\n", unsigned(address_));
    } else {
        Serial.println("BME280 nicht gefunden (0x76/0x77), neuer Versuch in 5 s.");
    }
    return ready_;
}
Measurements BmeSensor::read() {
    if (!ready_) {
        if (millis() - lastTryMs_ >= cfg::SensorRetryMs) begin();
        if (!ready_) return Measurements::missing();
    }
    Wire.beginTransmission(address_);
    if (Wire.endTransmission() != 0) {
        ready_ = false;
        lastTryMs_ = millis();
        Serial.println("BME280 Verbindung verloren.");
        return Measurements::missing();
    }
    // Jeder geplante Aufruf triggert genau eine neue physische Messung.
    // Alle Kanaele stammen aus dem gleichen, abgeschlossenen Messzyklus.
    if (!bme_.takeForcedMeasurement()) {
        Serial.println("BME280 Messung: Timeout.");
        return Measurements::missing();
    }
    Measurements s{{bme_.readTemperature(), bme_.readHumidity(), bme_.readPressure() / 100.0f}};
    if (s.value[0] < -40.0f || s.value[0] > 85.0f) s.value[0] = NAN;
    if (s.value[1] < 0.0f || s.value[1] > 100.0f) s.value[1] = NAN;
    if (s.value[2] < 300.0f || s.value[2] > 1100.0f) s.value[2] = NAN;
    Serial.printf("T: %.2f C | H: %.2f %% | P: %.2f hPa\n",
                  s.value[0], s.value[1], s.value[2]);
    return s;
}
