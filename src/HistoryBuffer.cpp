#include "HistoryBuffer.h"
#include <algorithm>
void HistoryBin::add(float value){
    if(!std::isfinite(value))return;
    if(!count)min=max=value;
    else {min=std::min(min,value);max=std::max(max,value);}
    sum+=value;++count;
}
void HistoryBuffer::reset(uint64_t endMs,uint32_t seconds){
    endMs_=endMs;durationMs_=uint64_t(seconds?seconds:1)*1000u;
    startMs_=int64_t(endMs_)-int64_t(durationMs_)+1;
    samples_=0;
    for(int x=0;x<cfg::Width;++x)
        for(int c=0;c<cfg::Channels;++c)bins_[x][c]={};
}
void HistoryBuffer::add(const LogRecord& r){
    if(recordValid(r))addValid(r.tickMs,r.sample);
}
void HistoryBuffer::addLegacy(const LegacyLogRecord& r){
    if(legacyRecordValid(r))addValid(uint64_t(r.tick)*1000u,r.sample);
}
void HistoryBuffer::addV2(const V2LogRecord& r){
    if(v2RecordValid(r))addValid(uint64_t(r.tick)*1000u,r.sample);
}
void HistoryBuffer::addValid(uint64_t tickMs,const Measurements& sample){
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
}
