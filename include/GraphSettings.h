#pragma once
#include "AppConfig.h"
#include "GraphSmoother.h"
#include <cmath>

struct GraphStyle {
    cfg::Range range;
    uint16_t color;
    bool visible;
    uint8_t smoothWindow;
};

class GraphSettings {
public:
    GraphSettings() {
        for(int c=0;c<cfg::Channels;++c)
            styles_[c]={cfg::Ranges[c],cfg::Colors[c],true,cfg::SmoothDefaults[c]};
    }
    static bool validRange(cfg::Range range) {
        return std::isfinite(range.min) && std::isfinite(range.max) &&
               range.min<range.max && std::isfinite(range.max-range.min);
    }
    const GraphStyle& style(int c) const {return styles_[c];}
    bool visible(int c) const {return c>=0 && c<cfg::Channels && styles_[c].visible;}
    bool toggle(int c) {
        if(c<0 || c>=cfg::Channels) return false;
        styles_[c].visible=!styles_[c].visible;return true;
    }
    bool setVisible(int c,bool visible) {
        if(c<0 || c>=cfg::Channels) return false;
        styles_[c].visible=visible;return true;
    }
    bool setColor(int c,uint16_t color) {
        if(c<0 || c>=cfg::Channels || !color) return false; // Schwarz = Hintergrund.
        styles_[c].color=color;return true;
    }
    bool setSmooth(int c,uint8_t window){
        if(c<0 || c>=cfg::Channels || !GraphSmoother::validWindow(window))return false;
        styles_[c].smoothWindow=window;return true;
    }
    bool setRange(int c,cfg::Range range){
        if(c<0 || c>=cfg::Channels || !validRange(range))return false;
        styles_[c].range=range;return true;
    }
    bool setRanges(const cfg::Range (&ranges)[cfg::Channels]) {
        for(int c=0;c<cfg::Channels;++c) if(!validRange(ranges[c])) return false;
        // Alle oder keine uebernehmen; keine halb geaenderte Skalierung.
        for(int c=0;c<cfg::Channels;++c) styles_[c].range=ranges[c];
        return true;
    }
private:
    GraphStyle styles_[cfg::Channels];
};
