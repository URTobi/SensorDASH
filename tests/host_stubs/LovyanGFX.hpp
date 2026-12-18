// Nur fuer Hosttest: simuliert die von UI verwendeten Zeichenfunktionen.
#pragma once
#include <stdint.h>
#include <cstring>
#include <vector>
#include <string>
namespace lgfx {
enum class textdatum_t {top_left,middle_center};
namespace fonts {constexpr int Font0=0;}
class LovyanGFX {
    int size_=1;
    uint16_t color_=0;
public:
    struct Text {std::string value;int x,y;uint16_t color;};
    std::vector<Text> strings;
    std::vector<uint16_t> stringColors;
    void setTextDatum(textdatum_t){}
    void setTextSize(int size){size_=size;}
    int textWidth(const char* s){return int(std::strlen(s))*6*size_;}
    void setTextColor(uint16_t color,uint16_t){color_=color;}
    void fillRoundRect(int,int,int,int,int,uint16_t){}
    void drawRoundRect(int,int,int,int,int,uint16_t){}
    void drawString(const char* s,int x,int y){stringColors.push_back(color_);strings.push_back({s,x,y,color_});}
    void drawCircle(int,int,int,uint16_t){}
    void fillRect(int,int,int,int,uint16_t){}
    void setFont(const int*){}
};
}
