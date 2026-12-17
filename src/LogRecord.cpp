#include "LogRecord.h"
#include "CivilClock.h"

namespace {
uint32_t crcBytes(const void* ptr,size_t length){
    const auto* data=reinterpret_cast<const uint8_t*>(ptr);
    uint32_t crc=0xFFFFFFFFu;
    for(size_t i=0;i<length;++i){
        crc^=data[i];
        for(int bit=0;bit<8;++bit)crc=(crc>>1)^(0xEDB88320u & (0u-(crc&1u)));
    }
    return crc^0xFFFFFFFFu;
}
}
uint32_t recordCrc(const LogRecord& r){return crcBytes(&r,offsetof(LogRecord,crc));}
LogRecord makeRecord(uint64_t tickMs,const Measurements& sample,uint32_t stamp,uint32_t ms){
    if(!CivilClock::validStamp(stamp) || ms>999){stamp=0;ms=0;}
    LogRecord r{tickMs,sample,stamp,ms,0};
    r.crc=recordCrc(r);return r;
}
bool recordValid(const LogRecord& r){
    return r.tickMs!=0 && r.tickMs<=uint64_t(INT64_MAX)-1000u &&
           ((!r.localStamp && !r.localMs) ||
           (CivilClock::validStamp(r.localStamp) && r.localMs<=999)) &&
           r.crc==recordCrc(r);
}
bool legacyRecordValid(const LegacyLogRecord& r){
    return r.tick!=0 && r.crc==crcBytes(&r,offsetof(LegacyLogRecord,crc));
}
bool v2RecordValid(const V2LogRecord& r){
    return r.tick!=0 && (!r.localStamp || CivilClock::validStamp(r.localStamp)) &&
           r.crc==crcBytes(&r,offsetof(V2LogRecord,crc));
}
LogRecord upgradeRecord(const LegacyLogRecord& r){
    return legacyRecordValid(r)?makeRecord(uint64_t(r.tick)*1000u,r.sample):LogRecord{};
}
LogRecord upgradeRecord(const V2LogRecord& r){
    return v2RecordValid(r)?makeRecord(uint64_t(r.tick)*1000u,r.sample,r.localStamp):LogRecord{};
}
