#include "NumberEntry.h"
#include <cstdio>
#include <cstring>
#include <cstdlib>
#include <cerrno>
#include <cmath>

void NumberEntry::begin(float value) {
    initial_=value;
    snprintf(text_,sizeof text_,"%.8g",value);
    fresh_=true;
}
void NumberEntry::add(char c) {
    const size_t n=strlen(text_);
    if(n+1<sizeof text_) {text_[n]=c;text_[n+1]=0;}
}
void NumberEntry::digit(int n) {
    if(n<0 || n>9) return;
    if(fresh_) clear();
    add(char('0'+n));
}
void NumberEntry::decimal() {
    if(fresh_) clear();
    if(strchr(text_,'.') || strchr(text_,'e') || strchr(text_,'E')) return;
    if(!text_[0] || strcmp(text_,"-")==0) add('0');
    add('.');
}
void NumberEntry::sign() {
    fresh_=false;
    size_t n=strlen(text_);
    if(text_[0]=='-') memmove(text_,text_+1,n);
    else if(n+1<sizeof text_) {memmove(text_+1,text_,n+1);text_[0]='-';}
}
void NumberEntry::erase() {
    fresh_=false;
    const size_t n=strlen(text_);
    if(n) text_[n-1]=0;
}
void NumberEntry::clear() {text_[0]=0;fresh_=false;}
bool NumberEntry::value(float& out) const {
    if(fresh_) {out=initial_;return std::isfinite(out);}
    if(!text_[0]) return false;
    char* end=nullptr;errno=0;
    const float v=strtof(text_,&end);
    if(end==text_ || *end || errno==ERANGE || !std::isfinite(v)) return false;
    out=v; return true;
}
