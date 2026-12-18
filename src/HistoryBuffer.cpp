#include "HistoryBuffer.h"
#include <algorithm>
#include <new>
#if defined(ARDUINO_ARCH_ESP32)
#include <esp_heap_caps.h>
#endif

namespace {
uint64_t distance(uint64_t a,uint64_t b){return a>=b?a-b:b-a;}
}
void HistoryBin::add(float value){
    if(!std::isfinite(value))return;
    if(!count)min=max=value;
    else {min=std::min(min,value);max=std::max(max,value);}
    sum+=value;++count;
}
HistoryBuffer::~HistoryBuffer(){
#if defined(ARDUINO_ARCH_ESP32)
    if(points_)heap_caps_free(points_);
#else
    delete[] points_;
#endif
}
void HistoryBuffer::allocateCursor(){
    if(points_)return;
#if defined(ARDUINO_ARCH_ESP32)
    // Zusatzspeicher in PSRAM, nicht im DMA-RAM des SD-Controllers.
    points_=static_cast<HistoryPoint*>(heap_caps_malloc(
        sizeof(HistoryPoint)*cfg::Width,MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT));
    // Ohne PSRAM nur internen RAM verwenden, wenn genuegend Reserve bleibt.
    if(!points_ && heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL|MALLOC_CAP_8BIT)
                   >=sizeof(HistoryPoint)*cfg::Width+32768u)
        points_=static_cast<HistoryPoint*>(heap_caps_malloc(
            sizeof(HistoryPoint)*cfg::Width,MALLOC_CAP_INTERNAL|MALLOC_CAP_8BIT));
    if(points_)for(int x=0;x<cfg::Width;++x)new(points_+x) HistoryPoint{};
#else
    points_=new(std::nothrow) HistoryPoint[cfg::Width]{};
#endif
}
void HistoryBuffer::reset(uint64_t endMs,uint32_t seconds){
    endMs_=endMs;durationMs_=uint64_t(seconds?seconds:1)*1000u;
    startMs_=int64_t(endMs_)-int64_t(durationMs_)+1;
    samples_=0;
    allocateCursor();
    for(int x=0;x<cfg::Width;++x){
        for(int c=0;c<cfg::Channels;++c)bins_[x][c]={};
        if(points_)points_[x]={};
    }
}
void HistoryBuffer::add(const LogRecord& r){
    if(recordValid(r))addValid(r.tickMs,r.sample,r.localStamp,r.localMs);
}
void HistoryBuffer::addLegacy(const LegacyLogRecord& r){
    if(legacyRecordValid(r))addValid(uint64_t(r.tick)*1000u,r.sample,0,0);
}
void HistoryBuffer::addV2(const V2LogRecord& r){
    if(v2RecordValid(r))addValid(uint64_t(r.tick)*1000u,r.sample,r.localStamp,0);
}
void HistoryBuffer::addValid(uint64_t tickMs,const Measurements& sample,uint32_t stamp,uint32_t localMs){
    // Vergleich vor Subtraktion verhindert Overflow bei defekten Extremwerten.
    if(int64_t(tickMs)<startMs_ || tickMs>endMs_)return;
    const uint64_t offset=uint64_t(int64_t(tickMs)-startMs_);
    const int x=int(offset*cfg::Width/durationMs_);
    if(x<0 || x>=cfg::Width)return;
    bool valid=false;
    for(int c=0;c<cfg::Channels;++c){
        bins_[x][c].add(sample.value[c]);valid|=sample.valid(c);
    }
    if(valid)++samples_;
    if(points_){
        // Waehle echten Record mit kleinstem Abstand zur Spaltenmitte.
        // Vergleich im relativen Zeitfenster (auch bei negativem startMs_).
        // Bei Gleichstand gewinnt der aeltere Record.
        const uint64_t center=(uint64_t(2*x+1)*durationMs_)/(2u*cfg::Width);
        HistoryPoint& p=points_[x];
        if(!p.tickMs){p={tickMs,sample,stamp,localMs};return;}
        const uint64_t oldOffset=uint64_t(int64_t(p.tickMs)-startMs_);
        const auto d=distance(offset,center), old=distance(oldOffset,center);
        if(d<old || (d==old && tickMs<p.tickMs))p={tickMs,sample,stamp,localMs};
    }
}
