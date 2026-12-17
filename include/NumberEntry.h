#pragma once
#include <cstddef>

// Kleiner, testbarer Dezimalzahl-Editor (kein dynamischer Heap).
class NumberEntry {
public:
    void begin(float value);
    void digit(int n);
    void decimal();
    void sign();
    void erase();
    void clear();
    bool value(float& out) const;
    const char* text() const {return text_;}
private:
    void add(char c);
    char text_[20]{};
    bool fresh_=false;
    float initial_=0;
};
