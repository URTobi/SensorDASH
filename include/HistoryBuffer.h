#pragma once
#include "LogRecord.h"

struct HistoryBin {
    float min,max,sum;
    uint32_t count;
    void add(float value);
    float mean() const {return count?sum/count:NAN;}
};

// Ein tatsaechlich gespeicherter Datensatz nahe der jeweiligen Spaltenmitte.
// tickMs=0 bedeutet: kein Datensatz in dieser Spalte.
struct HistoryPoint {
    uint64_t tickMs;
    Measurements sample;
    uint32_t localStamp,localMs;
};
class HistoryBuffer {
public:
    HistoryBuffer()=default;
    ~HistoryBuffer();
    HistoryBuffer(const HistoryBuffer&)=delete;
    HistoryBuffer& operator=(const HistoryBuffer&)=delete;
    void reset(uint64_t endMs,uint32_t seconds);
    void add(const LogRecord& record);
    void addLegacy(const LegacyLogRecord& record);
    void addV2(const V2LogRecord& record);
    int64_t start() const {return startMs_;}
    uint64_t end() const {return endMs_;}
    uint64_t durationMs() const {return durationMs_;}
    uint32_t samples() const {return samples_;}
    const HistoryBin& at(int x,int c) const {return bins_[x][c];}
    bool cursorAvailable() const{return points_!=nullptr;}
    const HistoryPoint* pointAt(int x) const {
        return points_ && x>=0 && x<cfg::Width && points_[x].tickMs ? &points_[x]:nullptr;
    }
private:
    void addValid(uint64_t tickMs,const Measurements& sample,uint32_t stamp,uint32_t localMs);
    void allocateCursor();
    HistoryBin bins_[cfg::Width][cfg::Channels]{};
    // Erst bei der ersten Historienabfrage reservieren; SD-Mount-RAM unveraendert.
    HistoryPoint* points_=nullptr;
    int64_t startMs_=0;
    uint64_t endMs_=0,durationMs_=1000;
    uint32_t samples_=0;
};
