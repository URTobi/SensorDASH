#pragma once
#include "AppConfig.h"

// Festes 1-Hz-Raster und monotone Betriebszeit, auch ueber millis()-Ueberlauf.
// Keine NVS-Abtastrate mehr. Fehlende Slots werden nicht nachgemessen.
class SampleScheduler {
public:
    void start(uint32_t now){lastMs_=now;elapsedMs_=0;phase_=0;}
    uint32_t advance(uint32_t now){
        const uint32_t delta=now-lastMs_;
        lastMs_=now;elapsedMs_+=delta;
        const uint64_t phase=uint64_t(phase_)+delta;
        phase_=phase%cfg::SampleIntervalMs;
        return uint32_t(phase/cfg::SampleIntervalMs);
    }
    uint64_t elapsedAt(uint32_t now) const {return elapsedMs_+uint32_t(now-lastMs_);}
private:
    uint32_t lastMs_=0,phase_=0;
    uint64_t elapsedMs_=0;
};
