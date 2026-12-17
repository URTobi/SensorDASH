#pragma once
#include "Measurements.h"
#include <stdint.h>
#include <stddef.h>

struct LegacyLogRecord { // v1: nur lesen
    uint32_t tick;
    Measurements sample;
    uint32_t crc;
};
struct V2LogRecord { // v2: nur lesen
    uint32_t tick;
    Measurements sample;
    uint32_t localStamp;
    uint32_t crc;
};
static_assert(sizeof(LegacyLogRecord)==20 && offsetof(LegacyLogRecord,crc)==16,"Logformat v1");
static_assert(sizeof(V2LogRecord)==24 && offsetof(V2LogRecord,crc)==20,"Logformat v2");

// v3: 32 Byte little endian. Betriebstick in Millisekunden, getrennt von
// manueller lokaler Kalenderzeit (0 = unbekannt). Auch mehrere Werte/Sekunde.
struct LogRecord {
    uint64_t tickMs;
    Measurements sample;
    uint32_t localStamp;
    uint32_t localMs;
    uint32_t crc;
};
static_assert(sizeof(LogRecord)==32 && offsetof(LogRecord,crc)==28,"Logformat v3");

uint32_t recordCrc(const LogRecord& record);
LogRecord makeRecord(uint64_t tickMs,const Measurements& sample,uint32_t localStamp=0,uint32_t localMs=0);
bool recordValid(const LogRecord& record);
bool legacyRecordValid(const LegacyLogRecord& record);
bool v2RecordValid(const V2LogRecord& record);
LogRecord upgradeRecord(const LegacyLogRecord& record);
LogRecord upgradeRecord(const V2LogRecord& record);
