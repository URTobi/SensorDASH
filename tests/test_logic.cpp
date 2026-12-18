#include <cassert>
#include <cmath>
#include <iostream>
#include "GraphBuffer.h"
#include "OverlayState.h"
#include "TouchGeometry.h"
#include "GraphSettings.h"
#include "NumberEntry.h"
#include "CivilClock.h"
#include "SampleScheduler.h"
#include <limits>
#include "LogRecord.h"
#include "HistoryBuffer.h"
#include "HistoryCursor.h"
int main() {
    using namespace cfg;
    for(int c=0;c<Channels;++c) {
        assert(GraphBuffer::mapY(Ranges[c].min,Ranges[c])==319);
        assert(GraphBuffer::mapY(Ranges[c].max,Ranges[c])==0);
        assert(GraphBuffer::mapY(Ranges[c].min-100,Ranges[c])==319);
        assert(GraphBuffer::mapY(Ranges[c].max+100,Ranges[c])==0);
        assert(GraphBuffer::mapY(NAN,Ranges[c])==Missing);
    }
    for(int i=0;i<320;++i) assert(GraphBuffer::mapY(i*0.1f,Ranges[0])==319-i);
    GraphBuffer graph;
    graph.clear();
    const Measurements a{{0,10,930}}, b{{31.9f,90,1000}};
    graph.push(a);graph.push(b);
    assert(graph.yAt(Width-2,0,Ranges[0])==319 && graph.yAt(Width-1,0,Ranges[0])==0);
    graph.skip(1);
    assert(graph.yAt(Width-1,0,Ranges[0])==Missing && graph.yAt(Width-2,0,Ranges[0])==0);

    TouchPoint p{};
    assert(mapTouch(0,0,p,false,false,false) && p.x==0 && p.y==319);
    assert(mapTouch(319,479,p,false,false,false) && p.x==479 && p.y==0);
    assert(mapTouch(20,120,p,false,false,false) && p.x==120 && p.y==299);
    const TouchRect view{24,272,132,38};
    assert(view.contains(p));
    assert(mapTouch(120,20,p,true,true,true) && p.x==359 && p.y==20);
    assert(!mapTouch(320,480,p,false,false,false));
    GraphSettings visibility;
    assert(visibility.visible(0)&&visibility.visible(1)&&visibility.visible(2));
    visibility.toggle(1); assert(!visibility.visible(1)&&visibility.visible(0)&&visibility.visible(2));
    visibility.toggle(1);assert(visibility.visible(1));
    // Remapping reuses the already recorded floating-point data.
    GraphSettings settings;
    graph.clear();
    graph.push(Measurements{{15.0f,55.0f,965.0f}});
    const int oldY=graph.yAt(Width-1,0,settings.style(0).range);
    cfg::Range custom[Channels]={{10,20},{20,80},{900,1100}};
    assert(settings.setRanges(custom));
    assert(graph.valueAt(Width-1,0)==15.0f);
    assert(graph.yAt(Width-1,0,settings.style(0).range)==159);
    assert(graph.yAt(Width-1,0,settings.style(0).range)!=oldY);
    custom[0]={30,40}; custom[1]={90,10};
    assert(!settings.setRanges(custom));
    assert(settings.style(0).range.min==10); // No partial update.
    assert(!GraphSettings::validRange({2,2}));
    assert(!GraphSettings::validRange({NAN,1}));
    assert(!GraphSettings::validRange({0,INFINITY}));
    const float limit=std::numeric_limits<float>::max();
    assert(!GraphSettings::validRange({-limit,limit}));
    assert(GraphBuffer::mapY(15,{20,10})==Missing);
    assert(settings.setColor(0,0xFFE0) && settings.style(0).color==0xFFE0);
    assert(!settings.setColor(0,0) && settings.style(0).color==0xFFE0);

    NumberEntry entry;
    float number=0;
    entry.begin(31.9f);
    assert(entry.value(number) && number==31.9f);
    entry.digit(2);entry.digit(5);entry.decimal();entry.digit(7);
    assert(entry.value(number) && number==25.7f);
    entry.sign();assert(entry.value(number) && number==-25.7f);
    entry.erase();entry.digit(4);assert(entry.value(number) && number==-25.4f);
    entry.clear();assert(!entry.value(number));
    entry.sign();assert(!entry.value(number));
    entry.decimal();entry.digit(5);assert(entry.value(number) && number==-0.5f);
    entry.begin(100);entry.digit(7);assert(entry.value(number) && number==7);
    OverlayState ov;
    assert(!ov.visible()&&ov.onTouch(100));
    assert(!ov.update(5099));assert(!ov.onTouch(4500));
    assert(!ov.update(9499)&&ov.update(9500)&&!ov.visible());
    ov.onTouch(0xFFFFFF00u); assert(ov.update(uint32_t(0xFFFFFF00u+OverlayMs)));

    // Kalender, Schaltjahr, Uhrkorrektur, millis()-Ueberlauf.
    uint32_t stamp=0;
    assert(CivilClock::encode({2024,2,29,23,59,59},stamp));
    CivilDateTime c{};
    assert(CivilClock::decode(stamp,c) && c.day==29 && c.month==2 && c.year==2024);
    assert(!CivilClock::encode({2025,2,29,0,0,0},stamp));
    assert(!CivilClock::encode({2024,4,31,0,0,0},stamp));
    assert(!CivilClock::encode({2024,12,1,24,0,0},stamp));
    uint32_t maxStamp=0;
    assert(CivilClock::encode({2099,12,31,23,59,59},maxStamp) &&
           maxStamp==CivilClock::MaxStamp);
    uint32_t minStamp=0;
    assert(CivilClock::encode({2000,1,1,0,0,0},minStamp) &&
           minStamp==CivilClock::MinStamp);
    for(uint32_t t=CivilClock::MinStamp;t<CivilClock::MaxStamp-86400u;t+=86400u){
        uint32_t encoded=0;
        assert(CivilClock::decode(t,c) && CivilClock::encode(c,encoded) && t==encoded);
    }
    CivilClock calendar;
    calendar.update(50000u);assert(calendar.stamp()==0);
    assert(calendar.set(stamp,0xFFFFFF00u));
    calendar.update(0xFFFFFF00u+500u);assert(calendar.stamp()==stamp);
    calendar.update(0xFFFFFF00u+1000u);assert(calendar.stamp()==stamp+1);
    assert(CivilClock::decode(calendar.stamp(),c) && c.day==1 && c.month==3 && c.hour==0);
    assert(calendar.set(minStamp,1000));calendar.update(2000);assert(calendar.stamp()==minStamp+1);
    calendar.set(maxStamp,2000);calendar.update(3000);assert(calendar.stamp()==0);

    // Festes 1-Hz-Raster, auch bei millis()-Ueberlauf und verpassten Slots.
    SampleScheduler scheduler;
    const uint32_t base=0xFFFFFF00u;
    scheduler.start(base);
    uint32_t slots=0;
    for(uint32_t t=1;t<=60000;++t)slots+=scheduler.advance(base+t);
    assert(slots==60 && scheduler.elapsedAt(base+60000)==60000);
    scheduler.start(0);
    assert(scheduler.advance(999)==0 && scheduler.advance(1000)==1);
    assert(scheduler.advance(4500)==3 && scheduler.advance(5000)==1);
    assert(scheduler.elapsedAt(5000)==5000);

    // Glaettung nur beim Zeichnen; ungueltige Werte bleiben echte Luecken.
    GraphSmoother off(1),light(3),medium(5);
    assert(off.push(1000)==1000 && off.push(1002)==1002);
    assert(light.push(1000)==1000 && light.push(1002)==1001);
    assert(light.push(998)==1000 && light.push(1000)==1000);
    assert(std::isnan(light.push(NAN)) && light.push(980)==980);
    for(int i=0;i<5;++i)assert(medium.push(1000)==1000);
    assert(std::fabs(medium.push(1005)-1001)<0.0001f);
    GraphSmoother longWindow(10);
    for(int i=0;i<10;++i)longWindow.push(1000);
    assert(std::fabs(longWindow.push(1010)-1001)<0.0001f);
    assert(!GraphSmoother::validWindow(0) && !GraphSmoother::validWindow(4));
    assert(settings.style(cfg::Pressure).smoothWindow==5 &&
           settings.style(cfg::Humidity).smoothWindow==1);
    assert(!settings.setSmooth(cfg::Pressure,4));
    assert(settings.setSmooth(cfg::Temperature,10) && settings.style(0).smoothWindow==10);
    graph.clear();
    graph.push(Measurements{{20,50,1000}});
    graph.push(Measurements{{20,50,1005}});
    GraphSmoother renderOnly(5);
    renderOnly.push(graph.valueAt(Width-2,cfg::Pressure));
    assert(renderOnly.push(graph.valueAt(Width-1,cfg::Pressure))==1002.5f);
    assert(graph.valueAt(Width-1,cfg::Pressure)==1005);
    assert(makeRecord(1000,Measurements{{20,50,1005}}).sample.value[cfg::Pressure]==1005);
    calendar.set(stamp,0);calendar.update(200);
    assert(calendar.stamp()==stamp && calendar.millisecond()==200);

    LogRecord timed=makeRecord(12000,a,stamp,200);
    assert(recordValid(timed) && timed.localStamp==stamp && timed.localMs==200);
    timed.localMs++;assert(!recordValid(timed));
    assert(makeRecord(12000,a,123).localStamp==0);
    LogRecord ra=makeRecord(1000,a);
    assert(recordValid(ra));
    LogRecord damaged=ra; damaged.sample.value[0]=1;assert(!recordValid(damaged));
    assert(!recordValid(makeRecord(0,a)));
    HistoryBuffer hist;
    hist.reset(960000,960);
    hist.add(makeRecord(1000,a));hist.add(makeRecord(2000,b));hist.add(makeRecord(5000,b));
    hist.add(damaged);
    assert(hist.samples()==3);
    assert(hist.at(0,0).min==0 && hist.at(0,0).max==31.9f);
    assert(hist.at(0,0).count==2 && hist.at(1,0).count==0 && hist.at(2,0).count==1);
    // Voller Zeitraum 7 Tage mit 5 Hz.
    hist.reset(604800000,604800);
    for(uint64_t t=200;t<=604800000;t+=200)hist.add(makeRecord(t,a));
    assert(hist.samples()==3024000 && hist.at(479,0).count==6300);
    hist.reset(60000,3600);hist.add(makeRecord(60000,b));
    assert(hist.start()==-3539999 && hist.at(0,0).count==0 && hist.at(479,0).count==1);
    hist.reset(10000,1);
    for(uint64_t t=9200;t<=10000;t+=200)hist.add(makeRecord(t,a));
    assert(hist.samples()==5 && hist.at(479,0).count==1);
    // Historiencursor: echter Record nahe Pixelmitte, nicht der Mittelwert.
    assert(hist.cursorAvailable());
    hist.reset(4800000,4800); // 10 s pro Spalte, erste Mitte 5001 ms
    hist.add(makeRecord(1000,a,stamp,0));
    hist.add(makeRecord(4000,a,stamp,0));
    hist.add(makeRecord(5000,b,stamp+4,123));
    hist.add(makeRecord(9000,a,stamp+8,0));
    auto point=hist.pointAt(0);
    assert(point && point->tickMs==5000 && point->sample.value[0]==b.value[0] &&
           point->localStamp==stamp+4 && point->localMs==123);
    assert(hist.at(0,0).count==4 && hist.at(0,0).mean()!=point->sample.value[0]);
    assert(!hist.pointAt(-1) && !hist.pointAt(480) && !hist.pointAt(1));
    hist.add(makeRecord(5002,a,stamp+4,125)); // tie: older stays
    assert(hist.pointAt(0)->tickMs==5000);
    LogRecord corruptPoint=makeRecord(5001,a);
    corruptPoint.crc^=1;
    hist.add(corruptPoint);
    assert(hist.pointAt(0)->tickMs==5000);
    hist.add(makeRecord(4800000,b));
    assert(hist.pointAt(479)->tickMs==4800000);
    hist.reset(60000,3600); // negative start; right edge is populated only
    assert(!hist.pointAt(0) && !hist.pointAt(479));
    hist.add(makeRecord(60000,a));assert(hist.pointAt(479)->tickMs==60000);
    // Partial invalid raw record remains partial, never interpolated.
    hist.reset(480000,480);
    Measurements incomplete{{NAN,23.f,1000.f}};
    hist.add(makeRecord(1000,incomplete));
    assert(hist.pointAt(0) && !hist.pointAt(0)->sample.valid(0) &&
           hist.pointAt(0)->sample.value[1]==23.f);
    HistoryCursor cursor;
    cursor.begin({40,50},0xFFFFFF00u);
    assert(!cursor.hold({90,50},uint32_t(0xFFFFFF00u+cfg::CursorHoldMs-1)));
    assert(cursor.hold({90,50},uint32_t(0xFFFFFF00u+cfg::CursorHoldMs)) && cursor.x()==90);
    assert(cursor.hold({-3,50},500) && cursor.x()==0);
    assert(cursor.hold({900,50},501) && cursor.x()==479);
    assert(!cursor.release(502) && cursor.x()==-1);
    cursor.begin({40,50},1000);assert(cursor.release(1100));
    std::cout<<"Mapping, Rohwert-Ringpuffer, GraphSettings, Zahleneingabe, Touch, Overlay, Kalender, fest 1 Hz, Smooth/Rohwerte, CRC und Historie OK.\n";
}
