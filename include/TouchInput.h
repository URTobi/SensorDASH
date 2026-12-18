#pragma once
#include "TouchGeometry.h"
#include <stdint.h>

class TouchInput {
public:
    void begin();
    // Down einmal, Held regelmaessig (auch ohne Bewegung), Up einmal.
    bool poll(uint32_t now, TouchEvent& event);
private:
    bool pressed_ = false;
    uint32_t lastPoll_ = 0,lastContact_ = 0;
    TouchPoint lastPoint_{};
    bool release(TouchEvent& event);
    bool failedPoll(uint32_t now,TouchEvent& event);
};
