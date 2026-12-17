#pragma once
#include "TouchGeometry.h"
#include <stdint.h>

class TouchInput {
public:
    void begin();
    // Ein Ereignis beim Aufsetzen des Fingers, keine Wiederholung beim Halten.
    bool poll(uint32_t now, TouchPoint& point);
private:
    bool pressed_ = false;
    uint32_t lastPoll_ = 0;
};
