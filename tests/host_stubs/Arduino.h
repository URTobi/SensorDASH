#pragma once
#include <stdint.h>
struct MockSerial {
    void begin(unsigned){}
    void println(const char*){}
    template<typename... Args> void printf(const char*,Args...){}
};
extern MockSerial Serial;
inline uint32_t millis(){return 1234;}

inline void delay(unsigned){}
constexpr int INPUT=0,OUTPUT=1,LOW=0,HIGH=1;
inline void pinMode(int,int){}
inline void digitalWrite(int,int){}
