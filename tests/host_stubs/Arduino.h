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
