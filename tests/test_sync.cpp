#include "SdSyncWrite.h"
#include <cassert>
#include <cstring>
#include <cstdio>
#include <cstdlib>
#include <unistd.h>
#include <iostream>

int main(){
    char path[]="./sd-sync-test-XXXXXX";
    int fd=mkstemp(path);
    assert(fd>=0);
    assert(close(fd)==0);
    uint8_t initial[]={1,2,3,4};
    assert(writeSyncedBlock(path,0,initial,sizeof initial).ok());
    uint8_t replace[]={7,8};
    assert(writeSyncedBlock(path,1,replace,sizeof replace).ok());
    FILE* f=std::fopen(path,"rb");
    assert(f);
    uint8_t read[4]{};
    assert(std::fread(read,1,4,f)==4 && std::fgetc(f)==EOF);
    assert(std::fclose(f)==0);
    const uint8_t expected[]={1,7,8,4};
    assert(std::memcmp(read,expected,sizeof expected)==0);
    assert(writeSyncedBlock(path,UINT64_MAX,initial,sizeof initial).stage==SyncStage::Seek);
    assert(unlink(path)==0);
    assert(writeSyncedBlock(path,0,initial,sizeof initial).stage==SyncStage::Open);
    std::cout<<"POSIX Blockwrite, Offset-Retry, fsync/close und Fehlerpfade OK.\n";
}
