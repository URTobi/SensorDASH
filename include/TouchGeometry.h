#pragma once
#include "AppConfig.h"

struct TouchPoint { int x, y; };
enum class TouchPhase : uint8_t { Down, Held, Up, Cancel };
struct TouchEvent { TouchPhase phase; TouchPoint point; };
struct TouchRect {
    int x, y, w, h;
    bool contains(TouchPoint point) const {
        return point.x >= x && point.y >= y && point.x < x+w && point.y < y+h;
    }
};

// Rohkoordinaten im Portrait (0..319, 0..479) -> Querformat Rotation 1.
inline bool mapTouch(int rawX, int rawY, TouchPoint& result,
                     bool swapXY=cfg::TouchRawSwapXY,
                     bool flipX=cfg::TouchFlipX, bool flipY=cfg::TouchFlipY) {
    if (swapXY) { int tmp=rawX; rawX=rawY; rawY=tmp; }
    if (rawX<0 || rawX>=cfg::PanelWidth || rawY<0 || rawY>=cfg::PanelHeight) return false;
    int x=rawY;
    int y=cfg::PanelWidth-1-rawX;
    if (flipX) x=cfg::Width-1-x;
    if (flipY) y=cfg::Height-1-y;
    result={x,y};
    return true;
}
