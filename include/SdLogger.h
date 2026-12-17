#pragma once
#include <Arduino.h>
#include <FS.h>
#include <atomic>
#include <freertos/FreeRTOS.h>
#include <freertos/queue.h>
#include <freertos/task.h>
#include "LogRecord.h"
#include "HistoryBuffer.h"
#include "LogInfo.h"

class SdLogger {
public:
    // Mount/Ermitteln des Startticks einmal vor Beginn der Abtastung.
    bool begin();
    uint64_t firstTickMs() const {return firstTickMs_;}
    // Main loop: immer nonblocking. Queue voll = Verlust wird gezaehlt.
    bool enqueue(uint64_t tickMs,const Measurements& sample,uint32_t localStamp,uint32_t localMs);
    void requestFlush();
    // Nur Main-Loop (wie enqueue/requestHistory). Stoppt das Annehmen
    // neuer Messwerte sofort; SD-Operationen bleiben beim Worker.
    bool requestEject();
    bool requestHistory(uint64_t endMs,uint32_t seconds);
    LogInfo info() const;
    // Nur lesen, wenn info().history == Ready. Main ist einziger Requester.
    const HistoryBuffer& history() const { return history_; }
private:
#ifdef SENSORDASH_HOST_TEST
    friend struct SdLoggerTest;
#endif
    static const char* path(int versionIndex);
    static size_t recordSize(int versionIndex);
    struct HistoryRequest { uint64_t endMs; uint32_t seconds; };
    static void workerEntry(void* arg);
    void worker();
    void drainQueue(uint32_t now);
    void cancelHistory();
    bool performEject();
    // Ein Worker-Durchlauf: false = SD bereits sauber freigegeben.
    bool workerStep(uint32_t now);
    bool restoreTail();
    bool mountCard(bool oneBit);
    bool startWorker(uint32_t capacity,uint32_t queueLength);
    void releaseResources();
    bool scanFile(int versionIndex,uint64_t& first,uint64_t& last);
    uint32_t totalCount() const {return counts_[0]+counts_[1]+counts_[2];}
    int locate(uint32_t index,uint32_t& local) const;
    bool historyOpen();
    bool readHistoryAt(uint32_t index,LogRecord& r);
    void historyDone();
    bool readAt(File& f,uint32_t index,int versionIndex,LogRecord& r);
    bool writeBatch(uint32_t now);
    void beginHistory(const HistoryRequest& request);
    void historyStep();
    void historyError();

    QueueHandle_t queue_ = nullptr;
    QueueHandle_t requestQueue_ = nullptr;
    uint64_t firstTickMs_=1000;
    uint32_t counts_[3]{}; // v1 / v2 / v3; nur v3 wird beschrieben.
    uint32_t pendingCount_ = 0;
    uint32_t pendingSinceMs_ = 0;
    uint32_t lastAttemptMs_ = 0;
    // DMA-faehiger interner RAM erst NACH erfolgreichem Mount reservieren.
    LogRecord* pending_=nullptr;
    uint32_t batchCapacity_=0;
    uint8_t busBits_=0;

    std::atomic<SdState> sd_{SdState::Unavailable};
    std::atomic<EjectState> eject_{EjectState::None};
    std::atomic<HistoryState> historyState_{HistoryState::Idle};
    std::atomic<uint32_t> outstanding_{0}, written_{0}, dropped_{0}, progress_{0};
    std::atomic<uint32_t> flushRequest_{0};

    // Alle FS-Zugriffe in EINEM Worker; nie gleichzeitig lesen/schreiben.
    File readers_[3];
    HistoryBuffer history_;
    uint32_t cursor_=0, from_=0, until_=0;
    alignas(4) uint8_t readChunk_[cfg::LogReadChunk*sizeof(LogRecord)]{};
};
