#include "SdLogger.h"
#include "SdSyncWrite.h"
#include <cstdio>
#include <SD_MMC.h>
#include <algorithm>
#include <cstring>
#include <new>
#include <esp_heap_caps.h>

const char* SdLogger::path(int v){
    static const char* const names[]={"/sensordash-v1.bin","/sensordash-v2.bin","/sensordash-v3.bin"};
    return names[v];
}
size_t SdLogger::recordSize(int v){
    return v==0?sizeof(LegacyLogRecord):v==1?sizeof(V2LogRecord):sizeof(LogRecord);
}
bool SdLogger::readAt(File& f,uint32_t index,int v,LogRecord& r){
    if(!f.seek(index*recordSize(v)))return false;
    if(v==0){
        LegacyLogRecord old{};
        if(f.read(reinterpret_cast<uint8_t*>(&old),sizeof old)!=sizeof old)return false;
        r=upgradeRecord(old);
    } else if(v==1){
        V2LogRecord old{};
        if(f.read(reinterpret_cast<uint8_t*>(&old),sizeof old)!=sizeof old)return false;
        r=upgradeRecord(old);
    } else {
        if(f.read(reinterpret_cast<uint8_t*>(&r),sizeof r)!=sizeof r)return false;
    }
    return true;
}
bool SdLogger::scanFile(int v,uint64_t& first,uint64_t& last){
    counts_[v]=0;first=last=0;
    if(!SD_MMC.exists(path(v)))return true;
    File f=SD_MMC.open(path(v),FILE_READ);
    if(!f)return false;
    const uint32_t complete=f.size()/recordSize(v);
    uint32_t n=complete,checked=0;
    LogRecord tail{},head{};
    // Bis zum letzten CRC-gueltigen Record: alte Dateien bleiben read-only.
    while(n){
        if(!readAt(f,n-1,v,tail)){f.close();return false;}
        if(recordValid(tail))break;
        --n;
        if(++checked>128){f.close();return false;}
    }
    if(complete && !n){f.close();return false;}
    if(n && (!readAt(f,0,v,head) || !recordValid(head) || head.tickMs>tail.tickMs)){
        f.close();return false;
    }
    f.close();
    counts_[v]=n;
    if(n){first=head.tickMs;last=tail.tickMs;}
    return true;
}
bool SdLogger::restoreTail(){
    if(!SD_MMC.exists(path(2))){
        File f=SD_MMC.open(path(2),FILE_WRITE);
        if(!f)return false;
        f.close();
    }
    uint64_t ceiling=0,newest=0;
    // Von neu nach alt: bei fremden/ueberlappenden Altlogs nur Archiv,
    // damit der gut sortierte logische Zeitstrahl nicht beschaedigt wird.
    for(int v=2;v>=0;--v){
        uint64_t first=0,last=0;
        if(!scanFile(v,first,last)){
            if(v==2)return false;
            counts_[v]=0;Serial.println("Altlog nicht lesbar; Datei bleibt erhalten.");
        }
        if(!counts_[v])continue;
        if(ceiling && last>=ceiling){
            counts_[v]=0;Serial.println("Altlog ueberlappt neueres Log; nur Archiv.");
            continue;
        }
        if(!newest)newest=last;
        ceiling=first;
    }
    // Ausgeschaltete Zeit unbekannt. Wie bisher einen Sekundenabstand
    // zum letzten gueltigen Record beim Neustart ansetzen.
    if(newest)firstTickMs_=newest+1000u;
    written_.store(totalCount());
    return true;
}
int SdLogger::locate(uint32_t index,uint32_t& local) const {
    for(int v=0;v<3;++v){
        if(index<counts_[v]){local=index;return v;}
        index-=counts_[v];
    }
    return -1;
}

namespace {
constexpr uint32_t DmaCaps=MALLOC_CAP_INTERNAL|MALLOC_CAP_8BIT|MALLOC_CAP_DMA;
void printRam(const char* stage){
    Serial.printf("SD RAM %s: intern frei %lu, groesster DMA-Block %lu Bytes, PSRAM frei %lu\n",
                  stage,
                  (unsigned long)heap_caps_get_free_size(MALLOC_CAP_INTERNAL|MALLOC_CAP_8BIT),
                  (unsigned long)heap_caps_get_largest_free_block(DmaCaps),
                  (unsigned long)heap_caps_get_free_size(MALLOC_CAP_SPIRAM));
}
}

bool SdLogger::mountCard(bool oneBit){
    const int bits=oneBit?1:4;
    Serial.printf("SD Mount: %d Bit, CLK=%d CMD=%d D0=%d\n",
                  bits,cfg::SdClk,cfg::SdCmd,cfg::SdD0);
    // Bei 1 Bit werden nur CLK/CMD/D0 konfiguriert. Pinbelegung unveraendert.
    const bool pins=oneBit?
        SD_MMC.setPins(cfg::SdClk,cfg::SdCmd,cfg::SdD0):
        SD_MMC.setPins(cfg::SdClk,cfg::SdCmd,cfg::SdD0,cfg::SdD1,cfg::SdD2,cfg::SdD3);
    if(!pins){
        sd_.store(SdState::PinError);
        Serial.printf("SD: Pin-Konfiguration fehlgeschlagen (%d Bit).\n",bits);
        return false;
    }
    // Drittes Argument = format_if_mount_failed. IMMER false!
    if(!SD_MMC.begin("/sdcard",oneBit,false)){
        sd_.store(SdState::MountError);
        Serial.printf("SD: Mount fehlgeschlagen (%d Bit). Karte/Dateisystem pruefen.\n",bits);
        SD_MMC.end();
        return false;
    }
    if(SD_MMC.cardType()==CARD_NONE){
        sd_.store(SdState::NoCard);
        Serial.println("SD: keine Karte erkannt.");
        SD_MMC.end();
        return false;
    }
    busBits_=uint8_t(bits);
    Serial.printf("SD: Karte eingebunden (%d Bit).\n",bits);
    return true;
}

void SdLogger::releaseResources(){
    if(queue_){vQueueDelete(queue_);queue_=nullptr;}
    if(requestQueue_){vQueueDelete(requestQueue_);requestQueue_=nullptr;}
    if(pending_){heap_caps_free(pending_);pending_=nullptr;}
    batchCapacity_=0;
}

bool SdLogger::startWorker(uint32_t capacity,uint32_t queueLength){
    pending_=static_cast<LogRecord*>(heap_caps_malloc(capacity*sizeof(LogRecord),DmaCaps));
    if(pending_)
        for(uint32_t i=0;i<capacity;++i)new(pending_+i) LogRecord{};
    if(pending_){
        queue_=xQueueCreate(queueLength,sizeof(LogRecord));
        requestQueue_=xQueueCreate(1,sizeof(HistoryRequest));
    }
    if(!pending_ || !queue_ || !requestQueue_){
        releaseResources();
        sd_.store(SdState::RamError);
        Serial.printf("SD: RAM fehlt fuer %lu Records / Queue %lu.\n",
                      (unsigned long)capacity,(unsigned long)queueLength);
        return false;
    }
    batchCapacity_=capacity;
    sd_.store(SdState::Ready);
    if(xTaskCreatePinnedToCore(workerEntry,"SDLogger",6144,this,1,nullptr,0)!=pdPASS){
        releaseResources();
        sd_.store(SdState::WorkerError);
        Serial.println("SD: Worker konnte nicht starten.");
        return false;
    }
    Serial.printf("SD Puffer: %lu Records, Queue: %lu Records.\n",
                  (unsigned long)batchCapacity_,(unsigned long)queueLength);
    return true;
}

bool SdLogger::begin(){
    printRam("vor Mount");
    if(!mountCard(false)){
        // Bei Signal-/Kontaktproblemen mit den zusaetzlichen Datenleitungen
        // kann 1 Bit funktionieren. Keine Formatierung, keine Pin-Aenderung.
        delay(150);
        if(!mountCard(true)){
            printRam("nach Mount-Fehler");
            Serial.println("SD: Beide Modi fehlgeschlagen. Livebetrieb bleibt aktiv.");
            return false;
        }
    }
    printRam("nach Mount");
    if(!restoreTail()){
        sd_.store(SdState::FileError);
        Serial.println("SD: Logdatei nicht nutzbar. Vorhandene Datei sichern.");
        SD_MMC.end();
        return false;
    }
    if(!startWorker(cfg::LogBatchRecords,cfg::LogQueueRecords)){
        Serial.println("SD: Versuch mit kleinerem RAM-Puffer.");
        if(!startWorker(cfg::LogFallbackBatchRecords,cfg::LogFallbackQueueRecords)){
            printRam("Startfehler");
            SD_MMC.end();
            return false;
        }
    }
    printRam("bereit");
    Serial.printf("SD bereit (%u Bit). Vorhandene Datensaetze: %lu\n",
                  unsigned(busBits_),(unsigned long)totalCount());
    return true;
}

bool SdLogger::enqueue(uint64_t tickMs,const Measurements& sample,uint32_t localStamp,uint32_t localMs) {
    if(eject_.load()!=EjectState::None || !queue_)return false;
    LogRecord r=makeRecord(tickMs,sample,localStamp,localMs);
    outstanding_.fetch_add(1); // vor Send, damit Worker keinen Unterlauf ausloest
    if(xQueueSend(queue_,&r,0)!=pdTRUE) {
        outstanding_.fetch_sub(1);
        dropped_.fetch_add(1);
        return false;
    }
    return true;
}

void SdLogger::requestFlush(){
    if(eject_.load()==EjectState::None && sdOperational(sd_.load()))
        flushRequest_.store(true);
}
bool SdLogger::requestEject(){
    const EjectState state=eject_.load();
    if(state==EjectState::Failed){
        // Der fehlgeschlagene Versuch hat Puffer/Medium erhalten.
        eject_.store(EjectState::Requested);
        return true;
    }
    if(state!=EjectState::None || !sdOperational(sd_.load()) || !queue_)return false;
    // Einziger Produzent ist Main: nach diesem Store kommen KEINE weiteren
    // Samples, Flush-Auftraege oder History-Auftraege in die SD-Queues.
    eject_.store(EjectState::Requested);
    return true;
}
bool SdLogger::requestHistory(uint64_t endMs,uint32_t seconds) {
    if(eject_.load()!=EjectState::None || !requestQueue_ || !seconds ||
       historyState_.load()==HistoryState::Loading)return false;
    progress_.store(0);
    historyState_.store(HistoryState::Loading); // Main rendert ab jetzt nicht mehr History-Puffer
    HistoryRequest r{endMs,seconds};
    if(xQueueSend(requestQueue_,&r,0)!=pdTRUE) {
        historyState_.store(HistoryState::Error);
        return false;
    }
    return true;
}

LogInfo SdLogger::info() const {
    const EjectState eject=eject_.load(); // Safe erst nach allen vorherigen Stores sichtbar.
    return {sd_.load(),historyState_.load(),outstanding_.load(),written_.load(),
            dropped_.load(),progress_.load(),busBits_,eject};
}

void SdLogger::workerEntry(void* arg){
    static_cast<SdLogger*>(arg)->worker();
    vTaskDelete(nullptr); // Ein FreeRTOS-Task darf nicht einfach returnen.
}

bool SdLogger::writeBatch(uint32_t now) {
    if(!pendingCount_) return sd_.load()!=SdState::Error;
    lastAttemptMs_=now;
    sd_.store(SdState::Writing);
    // Fester Offset: nach Schreibfehler wird derselbe Block wiederholt (kein doppeltes Append).
    uint64_t endOffset=(uint64_t(counts_[2])+pendingCount_)*sizeof(LogRecord);
    if(endOffset>0xFFFFF000ULL) {
        sd_.store(SdState::Error);
        Serial.println("SD-Logdatei hat FAT32-Groessengrenze erreicht.");
        return false;
    }
    const size_t bytes=pendingCount_*sizeof(LogRecord);
    const uint64_t offset=uint64_t(counts_[2])*sizeof(LogRecord);
    char vfsPath[64];
    std::snprintf(vfsPath,sizeof vfsPath,"/sdcard%s",path(2));
    const auto synced=writeSyncedBlock(vfsPath,offset,
        reinterpret_cast<const uint8_t*>(pending_),bytes);
    bool ok=synced.ok();
    if(!ok)Serial.printf("SD: I/O Fehler, Stufe %u, errno %d\n",
                         unsigned(synced.stage),synced.error);
    // Vollstaendigen synchronisierten Block zuruecklesen, nicht nur den
    // letzten Record. Gleicher Offset bleibt bei jedem Fehler im RAM.
    if(ok){
        File verify=SD_MMC.open(path(2),FILE_READ);
        ok=verify && verify.seek(uint32_t(offset));
        const auto* expected=reinterpret_cast<const uint8_t*>(pending_);
        for(size_t pos=0;ok && pos<bytes;){
            const size_t n=std::min(bytes-pos,sizeof readChunk_);
            ok=verify.read(readChunk_,n)==n && std::memcmp(readChunk_,expected+pos,n)==0;
            pos+=n;
        }
        if(verify)verify.close();
    }
    if(!ok) {
        sd_.store(SdState::Error);
        Serial.println(eject_.load()==EjectState::None?
            "SD-Schreibfehler, Puffer bleibt erhalten; neuer Versuch in 30 s.":
            "SD-Schreibfehler beim Auswurf, Puffer bleibt erhalten.");
        return false;
    }
    counts_[2]+=pendingCount_;
    written_.store(totalCount());
    outstanding_.fetch_sub(pendingCount_);
    pendingCount_=0;
    sd_.store(SdState::Ready);
    Serial.printf("SD gespeichert, Datensaetze gesamt: %lu\n",(unsigned long)totalCount());
    return true;
}

bool SdLogger::historyOpen() {
    return bool(readers_[0]) || bool(readers_[1]) || bool(readers_[2]);
}
void SdLogger::historyError(){
    for(auto& f:readers_)if(f)f.close();
    historyState_.store(HistoryState::Error);
}
void SdLogger::historyDone(){
    for(auto& f:readers_)if(f)f.close();
    progress_.store(100);
    historyState_.store(HistoryState::Ready);
}
bool SdLogger::readHistoryAt(uint32_t index,LogRecord& r){
    uint32_t local;
    int v=locate(index,local);
    return v>=0 && readAt(readers_[v],local,v,r) && recordValid(r);
}
void SdLogger::beginHistory(const HistoryRequest& req){
    history_.reset(req.endMs,req.seconds);
    if(pendingCount_ && !writeBatch(millis())){historyError();return;}
    if(sd_.load()==SdState::Error){historyError();return;}
    const uint32_t total=totalCount();
    if(!total){historyDone();return;}
    for(int v=0;v<3;++v)if(counts_[v]){
        readers_[v]=SD_MMC.open(path(v),FILE_READ);
        if(!readers_[v]){historyError();return;}
    }
    // Suche nach Betriebszeit in ms, nicht nach Anzahl Messwerte.
    uint32_t lo=0,hi=total;
    LogRecord r{};
    while(lo<hi){
        const uint32_t mid=lo+(hi-lo)/2;
        if(!readHistoryAt(mid,r)){historyError();return;}
        if(int64_t(r.tickMs)<history_.start())lo=mid+1;
        else hi=mid;
    }
    from_=cursor_=lo;until_=total;
    if(cursor_>=until_)historyDone();
}
void SdLogger::historyStep(){
    if(!historyOpen())return;
    uint32_t local;
    const int v=locate(cursor_,local);
    if(v<0){historyError();return;}
    File& f=readers_[v];
    const uint32_t available=std::min(counts_[v]-local,until_-cursor_);
    const size_t n=std::min(uint32_t(cfg::LogReadChunk),available);
    const size_t size=recordSize(v);
    if(!n || !f.seek(local*size) || f.read(readChunk_,n*size)!=n*size){
        historyError();return;
    }
    for(size_t i=0;i<n;++i){
        if(v==0){
            LegacyLogRecord old{};
            std::memcpy(&old,readChunk_+i*size,size);
            history_.addLegacy(old);
        } else if(v==1){
            V2LogRecord old{};
            std::memcpy(&old,readChunk_+i*size,size);
            history_.addV2(old);
        } else {
            LogRecord r{};
            std::memcpy(&r,readChunk_+i*size,size);
            history_.add(r);
        }
    }
    cursor_+=n;
    progress_.store(uint32_t(uint64_t(cursor_-from_)*100/(until_-from_)));
    if(cursor_>=until_)historyDone();
}
void SdLogger::drainQueue(uint32_t now){
    LogRecord r{};
    while(pendingCount_<batchCapacity_ && xQueueReceive(queue_,&r,0)==pdTRUE){
        if(!pendingCount_)pendingSinceMs_=now;
        pending_[pendingCount_++]=r;
    }
}
void SdLogger::cancelHistory(){
    // Lesen bei Auswurf nicht weiterfuehren. Ein fertiger RAM-Snapshot darf
    // weiter angezeigt werden (keine weiteren Dateizugriffe).
    for(auto& f:readers_)if(f)f.close();
    HistoryRequest unused{};
    while(xQueueReceive(requestQueue_,&unused,0)==pdTRUE){}
    if(historyState_.load()==HistoryState::Loading)
        historyState_.store(HistoryState::Cancelled);
}
bool SdLogger::performEject(){
    eject_.store(EjectState::Flushing);
    flushRequest_.store(false);
    cancelHistory();

    // Den gesamten bei requestEject() bereits akzeptierten Datenbestand
    // schreiben. Auch nach fehlgeschlagenem vorherigen Versuch. Kein
    // Nachfuellen mehr durch Main. Bei Fehler NICHT ausbinden.
    for(;;){
        drainQueue(millis());
        if(!pendingCount_)break;
        if(!writeBatch(millis())){
            eject_.store(EjectState::Failed);
            Serial.println("SD Auswurf: Schreib-/Sync-Fehler. NICHT entnehmen; Retry Eject.");
            return false;
        }
    }
    if(outstanding_.load()!=0 || uxQueueMessagesWaiting(queue_)!=0 || pendingCount_!=0){
        eject_.store(EjectState::Failed);
        Serial.println("SD Auswurf: Puffer noch nicht leer. NICHT entnehmen.");
        return false;
    }

    // Alle Schreibdeskriptoren sind geschlossen, alle History-Reader
    // geschlossen, Queue leer, und kuenftige Main-Aufrufe werden blockiert.
    // Arduino SD_MMC.end() liefert keinen esp_err_t; cardType prueft
    // zusaetzlich den von Arduino gemeldeten Ausbindestatus.
    SD_MMC.end();
    if(SD_MMC.cardType()!=CARD_NONE){
        eject_.store(EjectState::Failed);
        Serial.println("SD Auswurf: Bus noch eingebunden. NICHT entnehmen.");
        return false;
    }
    releaseResources();
    sd_.store(SdState::Unavailable);
    eject_.store(EjectState::Safe); // ERST nach Write/Sync/Close/Unmount!
    Serial.println("SD sicher freigegeben. Karte kann entnommen werden. Logging pausiert.");
    return true;
}

bool SdLogger::workerStep(uint32_t now){
    const auto state=eject_.load();
    if(state==EjectState::Safe)return false;
    if(state==EjectState::Requested)return !performEject();
    // Fehlgeschlagener Auswurf: keine automatischen SD-Zugriffe mehr.
    // Nur ein bewusster erneuter Eject-Tap im UI startet einen Retry.
    if(state!=EjectState::None)return true;

    const bool canRetry=sd_.load()!=SdState::Error || now-lastAttemptMs_>=cfg::LogRetryMs;
    drainQueue(now);
    const bool manual=flushRequest_.exchange(false);
    const bool due=(sd_.load()==SdState::Error && canRetry) || pendingCount_>=batchCapacity_ ||
                   (pendingCount_ && now-pendingSinceMs_>=cfg::LogFlushIntervalMs);
    if((due||manual) && pendingCount_ && (canRetry||manual))writeBatch(now);
    if(manual && sd_.load()!=SdState::Error && uxQueueMessagesWaiting(queue_))
        flushRequest_.store(true);

    // Auswurf hat Vorrang vor allen noch nicht begonnenen Leseauftraegen.
    if(eject_.load()!=EjectState::None)return true;
    HistoryRequest req{};
    if(xQueueReceive(requestQueue_,&req,0)==pdTRUE){
        while(pendingCount_ && sd_.load()!=SdState::Error){
            if(eject_.load()!=EjectState::None)return true;
            if(!writeBatch(millis()))break;
            drainQueue(millis());
        }
        if(eject_.load()!=EjectState::None)return true;
        if(sd_.load()==SdState::Error)historyError();
        else beginHistory(req);
    }
    if(eject_.load()==EjectState::None && historyState_.load()==HistoryState::Loading)
        historyStep();
    return true;
}

void SdLogger::worker(){
    while(workerStep(millis())){
        // Nach Eject-Fehler bleibt der Worker ohne Dateizugriffe wartend.
        vTaskDelay(historyOpen()?1:(pdMS_TO_TICKS(5)?pdMS_TO_TICKS(5):1));
    }
}
