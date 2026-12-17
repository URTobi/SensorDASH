#include "CivilClock.h"
#include <cstring>
#include <cstdlib>

namespace {
bool leap(int year){return year%4==0 && (year%100!=0 || year%400==0);}
int monthDays(int year,int month){
    static const int days[]={31,28,31,30,31,30,31,31,30,31,30,31};
    return days[month-1]+(month==2 && leap(year)?1:0);
}
}

bool CivilClock::encode(const CivilDateTime& c,uint32_t& stamp){
    if(c.year<2000 || c.year>2099 || c.month<1 || c.month>12 ||
       c.day<1 || c.day>monthDays(c.year,c.month) ||
       c.hour<0 || c.hour>23 || c.minute<0 || c.minute>59 || c.second<0 || c.second>59)
        return false;
    uint32_t days=0;
    for(int y=2000;y<c.year;++y)days+=leap(y)?366:365;
    for(int m=1;m<c.month;++m)days+=monthDays(c.year,m);
    days+=c.day-1;
    stamp=MinStamp+days*86400u+c.hour*3600u+c.minute*60u+c.second;
    return true;
}
bool CivilClock::decode(uint32_t stamp,CivilDateTime& c){
    if(!validStamp(stamp))return false;
    uint32_t seconds=stamp-MinStamp,days=seconds/86400u;
    seconds%=86400u;
    c={2000,1,1,int(seconds/3600u),int(seconds/60u%60u),int(seconds%60u)};
    while(days>=uint32_t(leap(c.year)?366:365)){days-=leap(c.year)?366:365;++c.year;}
    while(days>=uint32_t(monthDays(c.year,c.month))){days-=monthDays(c.year,c.month);++c.month;}
    c.day=int(days)+1;
    return true;
}
CivilDateTime CivilClock::buildDate(){
    const char* date=__DATE__; // Nur Eingabevorschlag, niemals automatisch uebernommen.
    const char* months="JanFebMarAprMayJunJulAugSepOctNovDec";
    int month=1;
    for(int m=0;m<12;++m)if(std::strncmp(date,months+3*m,3)==0){month=m+1;break;}
    CivilDateTime c{std::atoi(date+7),month,std::atoi(date+4),0,0,0};
    uint32_t test;
    return encode(c,test)?c:CivilDateTime{2000,1,1,0,0,0};
}
void CivilClock::update(uint32_t now){
    const uint32_t delta=now-lastMs_; // uint32_t-Subtraktion behandelt millis()-Ueberlauf.
    lastMs_=now;
    if(!stamp_)return;
    const uint64_t elapsed=uint64_t(subMs_)+delta;
    const uint64_t next=uint64_t(stamp_)+elapsed/1000u;
    subMs_=elapsed%1000u;
    stamp_=next<=MaxStamp?uint32_t(next):0u;
}
bool CivilClock::set(uint32_t stamp,uint32_t now){
    if(!validStamp(stamp))return false;
    stamp_=stamp;lastMs_=now;subMs_=0;
    return true;
}
