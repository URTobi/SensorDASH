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
bool TouchInput::release(TouchEvent& event){
    if(!pressed_)return false;
    pressed_=false;
    event={TouchPhase::Up,lastPoint_};
    return true;
}
bool TouchInput::failedPoll(uint32_t now,TouchEvent& event){
    // Kurzzeitigen Lesefehler tolerieren; nach Timeout einen Up liefern.
    if(!pressed_ || now-lastContact_<cfg::TouchReleaseTimeoutMs)return false;
    release(event);event.phase=TouchPhase::Cancel;return true;
}
bool TouchInput::poll(uint32_t now, TouchEvent& event) {
    if (now - lastPoll_ < cfg::TouchPollMs) return false;
    lastPoll_ = now;
    Wire.beginTransmission(cfg::TouchAddress);
    Wire.write(uint8_t(0x02)); // TD_STATUS, P1_XH, P1_XL, P1_YH, P1_YL
    if (Wire.endTransmission(false) != 0) return failedPoll(now,event);
    if (Wire.requestFrom(cfg::TouchAddress, uint8_t(5)) != 5) return failedPoll(now,event);
    const int count = Wire.read() & 0x0F;
    const int xh=Wire.read(), xl=Wire.read(), yh=Wire.read(), yl=Wire.read();
    if (count == 0) return release(event);
    if (count > 2) return failedPoll(now,event);
    const int x=((xh&0x0F)<<8)|xl, y=((yh&0x0F)<<8)|yl;
    TouchPoint point{};
    if (!mapTouch(x,y,point)) return failedPoll(now,event);
    lastPoint_=point;lastContact_=now;
    event={pressed_?TouchPhase::Held:TouchPhase::Down,point};
    if(!pressed_)Serial.printf("Touch: roh %d,%d -> Bildschirm %d,%d\n",x,y,point.x,point.y);
    pressed_=true;
    return true;
}
