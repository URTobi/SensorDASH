#pragma once
#include <stdint.h>
#include <stddef.h>

// Explizit gepruefter VFS-Schreibvorgang. Kein O_CREAT/O_TRUNC/O_APPEND:
// bei Fehler kann der SD-Worker denselben Blockoffset erneut schreiben.
enum class SyncStage : uint8_t { Ok, Open, Seek, Write, Sync, Close };
struct SyncResult {
    SyncStage stage;
    int error;
    bool ok() const {return stage==SyncStage::Ok;}
};
SyncResult writeSyncedBlock(const char* vfsPath,uint64_t offset,const uint8_t* data,size_t bytes);
