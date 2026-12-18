// Testet den originalen SD-Logger gegen eine In-Memory-Dateisystem-API.
// Keine echte SD-Karte, kein Scheduler und keine Nebenlaeufigkeit.
#include <cassert>
#include <iostream>
#include "SdLogger.h"
#include <SD_MMC.h>
#include "CivilClock.h"
#include "SdSyncWrite.h"
#include <cerrno>
#include <esp_heap_caps.h>

MockSD SD_MMC;
MockSerial Serial;
namespace {
bool failSync=false, corruptFirst=false;
int writes=0;
}
// Simuliert nur VFS-Speicherung, Fehler und Readback; Produktions-Worker,
// Eject-State-Machine, Queue-Verhalten und Historie werden konkret getestet.
SyncResult writeSyncedBlock(const char* path,uint64_t offset,const uint8_t* data,size_t bytes){
    ++writes;
    if(std::strncmp(path,"/sdcard/",8)!=0)return {SyncStage::Open,ENOENT};
    File f=SD_MMC.open(path+7,"r+");
    if(!f)return {SyncStage::Open,EIO};
    if(!f.seek(size_t(offset))){f.close();return {SyncStage::Seek,EIO};}
    if(f.write(data,bytes)!=bytes){f.close();return {SyncStage::Write,EIO};}
    if(corruptFirst){
        const uint8_t corrupted=data[0]^1;
        assert(f.seek(size_t(offset)));
        assert(f.write(&corrupted,1)==1);
    }
    f.flush();f.close();
    return failSync?SyncResult{SyncStage::Sync,EIO}:SyncResult{SyncStage::Ok,0};
}

static uint32_t crc32(const void* ptr,size_t n){
    uint32_t crc=0xFFFFFFFFu;
    auto* bytes=static_cast<const uint8_t*>(ptr);
    for(size_t i=0;i<n;++i){
        crc^=bytes[i];
        for(int bit=0;bit<8;++bit)crc=(crc>>1)^(0xEDB88320u & (0u-(crc&1u)));
    }
    return crc^0xFFFFFFFFu;
}
struct SdLoggerTest {
    static uint32_t capacity(const SdLogger& logger){return logger.batchCapacity_;}
    static bool step(SdLogger& logger,uint32_t now=1234){return logger.workerStep(now);}
    static void drain(SdLogger& logger){logger.drainQueue(1234);}
    static void beginHistory(SdLogger& logger,uint64_t end){
        logger.historyState_.store(HistoryState::Loading);
        logger.beginHistory({end,3600});
    }
    static bool openReaders(SdLogger& logger){return logger.historyOpen();}
    static bool hasQueue(SdLogger& logger){return logger.queue_!=nullptr;}
    static uint32_t pendingCount(SdLogger& logger){return logger.pendingCount_;}
    static void release(SdLogger& logger){logger.releaseResources();}
    static void persist(SdLogger& logger,const LogRecord& r){
        logger.pending_[0]=r;
        logger.pendingCount_=1;
        logger.outstanding_.store(1);
        assert(logger.writeBatch(1234));
    }
    static void history(SdLogger& logger,uint64_t end,uint32_t seconds){
        logger.historyState_.store(HistoryState::Loading);
        logger.beginHistory({end,seconds});
        for(int i=0;i<20 && logger.info().history==HistoryState::Loading;++i)
            logger.historyStep();
        assert(logger.info().history==HistoryState::Ready);
    }
};
int main(){
    Measurements sample{{20,40,975}};
    auto old=SD_MMC.open("/sensordash-v1.bin",FILE_WRITE);
    // Mehr als ein Lesebatch, damit die Historie Dateigrenze und Chunkgrenze passiert.
    for(uint32_t tick=1;tick<=700;++tick){
        LegacyLogRecord r{tick,sample,0};
        r.crc=crc32(&r,offsetof(LegacyLogRecord,crc));
        assert(legacyRecordValid(r));
        assert(upgradeRecord(r).localStamp==0 && recordValid(upgradeRecord(r)));
        assert(old.write(reinterpret_cast<uint8_t*>(&r),sizeof r)==sizeof r);
    }
    old.close();
    uint32_t stamp;
    assert(CivilClock::encode({2026,12,17,13,0,0},stamp));
    auto previous=SD_MMC.open("/sensordash-v2.bin",FILE_WRITE);
    for(uint32_t tick=701;tick<=710;++tick){
        V2LogRecord r{tick,sample,stamp,0};
        r.crc=crc32(&r,offsetof(V2LogRecord,crc));
        assert(v2RecordValid(r));
        assert(upgradeRecord(r).tickMs==uint64_t(tick)*1000 && upgradeRecord(r).localMs==0);
        assert(previous.write(reinterpret_cast<uint8_t*>(&r),sizeof r)==sizeof r);
    }
    previous.close();
    SdLogger logger;
    assert(logger.begin() && logger.firstTickMs()==711000 && logger.info().written==710);
    // 5 Hz: 5 records in the same second. Manual time correction has no
    // effect on the monotonic history search.
    for(uint64_t t=711000;t<=711800;t+=200)
        SdLoggerTest::persist(logger,makeRecord(t,sample,stamp,uint32_t(t%1000)));
    SdLoggerTest::persist(logger,makeRecord(712000,sample,stamp-3600,0));
    assert(logger.info().written==716);
    SdLoggerTest::history(logger,712000,3600);
    assert(logger.history().samples()==716);
    SdLoggerTest::history(logger,712000,1);
    assert(logger.history().samples()==5);
    SdLoggerTest::history(logger,712000,2);
    assert(logger.history().samples()==6);
    assert(logger.history().pointAt(479) && logger.history().pointAt(479)->tickMs==712000 &&
           logger.history().pointAt(479)->localStamp==stamp-3600);
    SdLoggerTest::history(logger,710000,1);
    assert(logger.history().pointAt(479) && logger.history().pointAt(479)->tickMs==710000 &&
           logger.history().pointAt(479)->localStamp==stamp);
    SdLoggerTest::history(logger,700000,1);
    assert(logger.history().pointAt(479) && logger.history().pointAt(479)->tickMs==700000 &&
           logger.history().pointAt(479)->localStamp==0);
    auto legacy=SD_MMC.open("/sensordash-v1.bin",FILE_READ);
    assert(legacy.size()==700*sizeof(LegacyLogRecord));
    auto v2=SD_MMC.open("/sensordash-v2.bin",FILE_READ);
    assert(v2.size()==10*sizeof(V2LogRecord));
    auto newer=SD_MMC.open("/sensordash-v3.bin",FILE_READ);
    assert(newer.size()==6*sizeof(LogRecord));
    LogRecord r;
    assert(newer.read(reinterpret_cast<uint8_t*>(&r),sizeof r)==sizeof r);
    assert(recordValid(r) && r.localStamp==stamp && r.tickMs==711000);
    assert(newer.read(reinterpret_cast<uint8_t*>(&r),sizeof r)==sizeof r);
    assert(recordValid(r) && r.localMs==200 && r.tickMs==711200);
    newer.close();legacy.close();v2.close();
    SdLogger reboot;
    assert(reboot.begin() && reboot.firstTickMs()==713000 && reboot.info().written==716);
    SdLoggerTest::history(reboot,712000,3600);
    assert(reboot.history().samples()==716);
    assert(logger.info().busBits==4 && !SD_MMC.formatted);
    assert(SdLoggerTest::capacity(logger)==cfg::LogBatchRecords);
    SdLoggerTest::release(logger);SdLoggerTest::release(reboot);

    // Fallback to 1 bit, preserving all files.
    SD_MMC.mount4=false;
    SdLogger fallback;
    assert(fallback.begin() && fallback.info().busBits==1 && fallback.info().written==716);
    assert(!SD_MMC.formatted);
    SdLoggerTest::release(fallback);
    // Both mounts fail -> distinct status, no active queues.
    SD_MMC.mount1=false;
    SdLogger unavailable;
    assert(!unavailable.begin() && unavailable.info().sd==SdState::MountError);
    assert(!unavailable.requestHistory(1000,3600) && !unavailable.requestEject() && !SD_MMC.formatted);
    // Pin configuration failure.
    SD_MMC.pins4=SD_MMC.pins1=false;
    SdLogger pin;
    assert(!pin.begin() && pin.info().sd==SdState::PinError);
    // Missing card after successful controller mount.
    SD_MMC.pins4=SD_MMC.pins1=true;SD_MMC.mount4=SD_MMC.mount1=true;
    SD_MMC.present=false;
    SdLogger absent;
    assert(!absent.begin() && absent.info().sd==SdState::NoCard);
    SD_MMC.present=true;
    // Internal RAM permits only the smaller adaptive batch.
    mock_heap::allocationLimit()=cfg::LogFallbackBatchRecords*sizeof(LogRecord);
    SdLogger lowRam;
    assert(lowRam.begin() && lowRam.info().sd==SdState::Ready);
    assert(SdLoggerTest::capacity(lowRam)==cfg::LogFallbackBatchRecords);
    SdLoggerTest::release(lowRam);
    // If even fallback buffer fails, report RAM rather than missing card.
    mock_heap::allocationLimit()=0;
    SdLogger noRam;
    assert(!noRam.begin() && noRam.info().sd==SdState::RamError);
    mock_heap::allocationLimit()=1024u*1024u;
    assert(!SD_MMC.formatted);
    auto damaged=SD_MMC.open("/sensordash-v3.bin",FILE_WRITE);
    LogRecord bad{};
    damaged.write(reinterpret_cast<const uint8_t*>(&bad),sizeof bad);
    damaged.close();
    SdLogger fileError;
    assert(!fileError.begin() && fileError.info().sd==SdState::FileError);
    assert(!SD_MMC.formatted);
    // Empty eject should never perform an unnecessary write.
    SD_MMC=MockSD{}; SD_MMC.strictMount=true;
    SdLogger empty;
    assert(empty.begin() && empty.info().pending==0);
    const int writesBeforeEmpty=writes;
    assert(empty.requestEject() && !SdLoggerTest::step(empty));
    assert(empty.info().eject==EjectState::Safe && !SD_MMC.mounted);
    assert(writes==writesBeforeEmpty && !SD_MMC.endWithOpenFiles);

    // Safe eject: pending batch + queue with more records than one batch.
    // Active historical reader must be closed, accepted records all written.
    SD_MMC=MockSD{};
    SD_MMC.strictMount=true;
    SdLogger eject;
    assert(eject.begin());
    for(uint64_t t=1000;t<=10000;t+=1000)assert(eject.enqueue(t,sample,stamp,0));
    eject.requestFlush();
    assert(SdLoggerTest::step(eject) && eject.info().written==10);
    SdLoggerTest::beginHistory(eject,10000);
    assert(SdLoggerTest::openReaders(eject) && eject.info().history==HistoryState::Loading);
    uint64_t t=11000;
    for(uint32_t i=0;i<70;++i,t+=1000)assert(eject.enqueue(t,sample,stamp,0));
    SdLoggerTest::drain(eject);
    for(uint32_t i=0;i<cfg::LogQueueRecords;++i,t+=1000)assert(eject.enqueue(t,sample,stamp,0));
    const auto accepted=eject.info().pending;
    assert(accepted==70+cfg::LogQueueRecords);
    const int endsBefore=SD_MMC.endCalls;
    assert(eject.requestEject() && eject.info().eject==EjectState::Requested);
    assert(!eject.enqueue(t,sample,stamp,0));
    assert(!eject.requestHistory(t,3600));
    assert(!eject.requestEject());
    assert(!SdLoggerTest::step(eject));
    auto info=eject.info();
    assert(info.eject==EjectState::Safe && info.pending==0 && info.written==10+accepted);
    assert(info.history==HistoryState::Cancelled && !SdLoggerTest::openReaders(eject));
    assert(!SdLoggerTest::hasQueue(eject) && !SD_MMC.mounted && SD_MMC.endCalls==endsBefore+1);
    assert(!SD_MMC.endWithOpenFiles && !SD_MMC.formatted && info.dropped==0);
    assert(SD_MMC.fileSize("/sensordash-v3.bin")==size_t(info.written)*sizeof(LogRecord));
    const int opens=SD_MMC.openCalls;
    assert(!eject.enqueue(t,sample,stamp,0) && !eject.requestHistory(t,3600) && !eject.requestEject());
    eject.requestFlush();assert(!SdLoggerTest::step(eject));
    assert(SD_MMC.openCalls==opens && SD_MMC.endCalls==endsBefore+1);

    // Reboot continues only after last persisted accepted record.
    SdLogger retry;
    assert(retry.begin() && retry.firstTickMs()==t);
    assert(retry.enqueue(t,sample,stamp,0) && retry.enqueue(t+1000,sample,stamp,0));
    assert(retry.requestHistory(t+1000,3600)); // queued, not yet started
    assert(retry.requestEject());
    failSync=true;const int beforeErrorEnd=SD_MMC.endCalls;
    assert(SdLoggerTest::step(retry));
    assert(retry.info().eject==EjectState::Failed && retry.info().pending==2);
    assert(retry.info().history==HistoryState::Cancelled);
    assert(SD_MMC.mounted && SD_MMC.endCalls==beforeErrorEnd);
    const int writesOnFailure=writes;
    assert(SdLoggerTest::step(retry) && writes==writesOnFailure);
    assert(!retry.enqueue(t+2000,sample,stamp,0) && !retry.requestHistory(t+2000,3600));
    failSync=false;
    // Successful sync but corrupted FIRST record, not last: full readback
    // must detect it, retain the batch, forbid removal.
    corruptFirst=true;
    assert(retry.requestEject() && SdLoggerTest::step(retry));
    assert(retry.info().eject==EjectState::Failed && retry.info().pending==2);
    assert(SD_MMC.endCalls==beforeErrorEnd && SD_MMC.mounted);
    corruptFirst=false;
    const auto expectedSize=size_t(info.written+2)*sizeof(LogRecord);
    assert(retry.requestEject());
    SD_MMC.endFails=true;
    assert(SdLoggerTest::step(retry));
    assert(retry.info().eject==EjectState::Failed && retry.info().pending==0);
    assert(SD_MMC.mounted && SD_MMC.fileSize("/sensordash-v3.bin")==expectedSize);
    const int writesBeforeUnmountRetry=writes;
    SD_MMC.endFails=false;
    assert(retry.requestEject() && !SdLoggerTest::step(retry));
    assert(retry.info().eject==EjectState::Safe && writes==writesBeforeUnmountRetry);
    assert(!SD_MMC.mounted && !SD_MMC.endWithOpenFiles);
    assert(SD_MMC.fileSize("/sensordash-v3.bin")==expectedSize);
    std::cout<<"Safe Eject: volle Queue/RAM, History-Abbruch, Sync-Fehler, Readback-Fehler, Retry, Unmount und Neustart OK.\n";
    std::cout<<"4/1-Bit-Mount-Fallback, getrennte Fehlercodes, RAM-Puffer-Fallback OK.\n";
    std::cout<<"v1/v2-Altdaten, v3-Log 5 Hz, Zeitkorrektur, Historie ueber Dateigrenzen und Neustart OK.\n";
}
