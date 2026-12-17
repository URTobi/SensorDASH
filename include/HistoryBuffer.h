#pragma once
#include "LogRecord.h"

struct HistoryBin {
    float min,max,sum;
    uint32_t count;
    void add(float value);
    float mean() const {return count?sum/count:NAN;}
};
class HistoryBuffer {
public:
    void reset(uint64_t endMs,uint32_t seconds);
    void add(const LogRecord& record);
    void addLegacy(const LegacyLogRecord& record);
    void addV2(const V2LogRecord& record);
    int64_t start() const {return startMs_;}
    uint64_t end() const {return endMs_;}
    uint64_t durationMs() const {return durationMs_;}
    uint32_t samples() const {return samples_;}
    const HistoryBin& at(int x,int c) const {return bins_[x][c];}
private:
    void addValid(uint64_t tickMs,const Measurements& sample);
    HistoryBin bins_[cfg::Width][cfg::Channels]{};
    int64_t startMs_=0;
    uint64_t endMs_=0,durationMs_=1000;
    uint32_t samples_=0;
};
