#pragma once
#include "AppConfig.h"
#include "Measurements.h"

// Ringpuffer unveraenderter Messwerte. Mapping erst beim Zeichnen.
class GraphBuffer {
public:
    void clear();
    void push(const Measurements& sample);
    void skip(uint32_t count);
    float valueAt(int x,int channel) const;
    int16_t yAt(int x,int channel,cfg::Range range) const;
    static int16_t mapY(float value,cfg::Range range);
private:
    Measurements points_[cfg::Width]{};
    int head_=0;
};
