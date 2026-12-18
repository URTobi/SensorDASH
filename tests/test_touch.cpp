#include <cassert>
#include <iostream>
#include <Arduino.h>
#include <Wire.h>
#include "TouchInput.h"
MockSerial Serial;
MockWire Wire;
int main(){
    TouchInput touch;
    TouchEvent e{};
    touch.begin();
    uint32_t now=0;
    auto poll=[&](uint32_t elapsed){now+=elapsed;return touch.poll(now,e);};
    Wire.contact(100,50);
    assert(!poll(5)); // poll interval
    assert(poll(15) && e.phase==TouchPhase::Down && e.point.x==50 && e.point.y==219);
    assert(poll(20) && e.phase==TouchPhase::Held && e.point.x==50);
    Wire.contact(100,479);
    assert(poll(20) && e.phase==TouchPhase::Held && e.point.x==479);
    Wire.contact(0,0,0);
    assert(poll(20) && e.phase==TouchPhase::Up && e.point.x==479);
    assert(!poll(20)); // exactly one Up
    // transient failures must not manufacture a release or a second tap.
    Wire.contact(0,0);
    assert(poll(20) && e.phase==TouchPhase::Down);
    Wire.fail=true;
    assert(!poll(20) && !poll(100));
    Wire.fail=false;
    assert(poll(20) && e.phase==TouchPhase::Held);
    Wire.shortRead=true;
    assert(!poll(20));
    assert(poll(cfg::TouchReleaseTimeoutMs) && e.phase==TouchPhase::Cancel);
    assert(!poll(20));
    Wire.shortRead=false;
    assert(poll(20) && e.phase==TouchPhase::Down);
    Wire.contact(320,480); // invalid mapping, safely cancel if no valid contact returns.
    assert(!poll(20));
    assert(poll(cfg::TouchReleaseTimeoutMs) && e.phase==TouchPhase::Cancel);
    std::cout<<"FT6336U: Down, stationary Held, Drag, Up, I2C failure Cancel OK.\n";
}
