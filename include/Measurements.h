#pragma once
#include "AppConfig.h"
#include <cmath>

struct Measurements {
    float value[cfg::Channels];
    static Measurements missing() { return {{NAN, NAN, NAN}}; }
    bool valid(int channel) const { return std::isfinite(value[channel]); }
};
