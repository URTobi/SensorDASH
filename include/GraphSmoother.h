#pragma once
#include <stdint.h>
#include <cmath>

// Kausaler gleitender Mittelwert. Pro Zeichendurchlauf neu vom Rohwertpuffer
// aufgebaut; die Rohdaten werden nie veraendert. Fehlende Werte trennen Kurven.
class GraphSmoother {
public:
    static constexpr uint8_t MaxWindow=10;
    static bool validWindow(uint8_t n){return n==1 || n==3 || n==5 || n==10;}
    explicit GraphSmoother(uint8_t window):window_(validWindow(window)?window:1){}
    float push(float value){
        if(!std::isfinite(value)){reset();return NAN;}
        if(window_==1)return value;
        if(count_==window_)sum_-=values_[head_];
        else ++count_;
        values_[head_]=value;
        sum_+=value;
        head_=(head_+1)%window_;
        return float(sum_/count_);
    }
    void reset(){head_=count_=0;sum_=0;}
private:
    const uint8_t window_;
    float values_[MaxWindow]{};
    uint8_t head_=0,count_=0;
    double sum_=0; // ausreichend genau auch bei kleinen Druckaenderungen.
};
