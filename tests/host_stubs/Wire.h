#pragma once
#include <stdint.h>
struct MockWire {
    bool fail=false,shortRead=false;
    uint8_t bytes[5]{};
    unsigned index=0;
    void beginTransmission(uint8_t){}
    void write(uint8_t){}
    int endTransmission(bool=true){return fail?1:0;}
    uint8_t requestFrom(uint8_t,uint8_t count){index=0;return shortRead?0:count;}
    int read(){return index<5?bytes[index++]:-1;}
    void contact(int rawX,int rawY,int count=1){
        bytes[0]=uint8_t(count);
        bytes[1]=uint8_t(rawX>>8);bytes[2]=uint8_t(rawX);
        bytes[3]=uint8_t(rawY>>8);bytes[4]=uint8_t(rawY);
    }
};
extern MockWire Wire;
