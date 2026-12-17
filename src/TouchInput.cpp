#include <Arduino.h>
#include <Wire.h>
#include "AppConfig.h"
#include "TouchInput.h"

void TouchInput::begin() {
    pinMode(cfg::TouchIrq, INPUT);
    pinMode(cfg::TouchReset, OUTPUT);
    digitalWrite(cfg::TouchReset, LOW);
    delay(10);
    digitalWrite(cfg::TouchReset, HIGH);
    delay(120);
    Wire.beginTransmission(cfg::TouchAddress);
    Serial.println(Wire.endTransmission() == 0 ? "FT6336U erkannt (0x38)." :
                                                  "FT6336U nicht gefunden (0x38).");
}
bool TouchInput::poll(uint32_t now, TouchPoint& point) {
    if (now - lastPoll_ < cfg::TouchPollMs) return false;
    lastPoll_ = now;
    Wire.beginTransmission(cfg::TouchAddress);
    Wire.write(uint8_t(0x02)); // TD_STATUS, P1_XH, P1_XL, P1_YH, P1_YL
    if (Wire.endTransmission(false) != 0) return false;
    if (Wire.requestFrom(cfg::TouchAddress, uint8_t(5)) != 5) return false;
    const int count = Wire.read() & 0x0F;
    const int xh=Wire.read(), xl=Wire.read(), yh=Wire.read(), yl=Wire.read();
    if (count == 0) { pressed_ = false; return false; }
    if (count > 2 || pressed_) return false;
    const int x=((xh&0x0F)<<8)|xl, y=((yh&0x0F)<<8)|yl;
    if (!mapTouch(x,y,point)) {
        Serial.printf("Touch Rohdaten ausserhalb Portrait: %d,%d\n",x,y);
        return false;
    }
    pressed_ = true;
    Serial.printf("Touch: roh %d,%d -> Bildschirm %d,%d\n",x,y,point.x,point.y);
    return true;
}
