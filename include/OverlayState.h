#pragma once
#include "AppConfig.h"

// Sichtbarkeit der Platzhalter, unabhaengig von Grafik und Touchhardware.
class OverlayState {
public:
    bool onTouch(uint32_t now) {
        lastTouch_ = now;
        bool changed = !visible_;
        visible_ = true;
        return changed;
    }
    bool update(uint32_t now) {
        if (visible_ && now - lastTouch_ >= cfg::OverlayMs) {
            visible_ = false;
            return true;
        }
        return false;
    }
    bool visible() const { return visible_; }
    void hide(){visible_=false;}
private:
    bool visible_ = false;
    uint32_t lastTouch_ = 0;
};
