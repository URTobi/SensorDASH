#pragma once
#include "TouchGeometry.h"

// Halten ist nur in der Historienansicht aktiv. Kurzer Tap = bisheriges Menue.
class HistoryCursor {
public:
    void begin(TouchPoint point,uint32_t now){
        started_=now;x_=point.x;tracking_=true;active_=false;
    }
    bool hold(TouchPoint point,uint32_t now){
        if(!tracking_)return false;
        if(!active_ && now-started_<cfg::CursorHoldMs)return false;
        const int x=point.x<0?0:point.x>=cfg::Width?cfg::Width-1:point.x;
        const bool changed=!active_ || x!=x_;
        x_=x;active_=true;
        return changed;
    }
    bool release(uint32_t now){
        const bool tap=tracking_ && !active_ && now-started_<cfg::CursorHoldMs;
        reset();return tap;
    }
    void reset(){tracking_=active_=false;x_=-1;}
    bool tracking() const{return tracking_;}
    bool active() const{return active_;}
    int x() const{return active_?x_:-1;}
private:
    uint32_t started_=0;
    int x_=-1;
    bool tracking_=false,active_=false;
};
