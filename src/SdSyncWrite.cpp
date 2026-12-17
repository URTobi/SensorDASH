#include "SdSyncWrite.h"
#include <fcntl.h>
#include <unistd.h>
#include <cerrno>
#include <limits>

SyncResult writeSyncedBlock(const char* path,uint64_t offset,const uint8_t* data,size_t bytes){
    // Nicht stillschweigend 64-Bit-Offsets auf einen kleineren off_t kuerzen.
    const uint64_t maxOffset=uint64_t(std::numeric_limits<off_t>::max());
    if(offset>maxOffset || bytes>maxOffset-offset)return {SyncStage::Seek,EFBIG};
    if(!data || !bytes)return {SyncStage::Write,EINVAL};
    const int fd=open(path,O_WRONLY);
    if(fd<0)return {SyncStage::Open,errno};
    SyncResult result{SyncStage::Ok,0};
    if(lseek(fd,static_cast<off_t>(offset),SEEK_SET)!=static_cast<off_t>(offset)){
        result={SyncStage::Seek,errno};
    } else {
        size_t done=0;
        while(done<bytes){
            const auto n=write(fd,data+done,bytes-done);
            if(n<0 && errno==EINTR)continue;
            if(n<=0){result={SyncStage::Write,n==0?EIO:errno};break;}
            done+=size_t(n);
        }
        // Auch einen teilweise geschriebenen Block soweit moeglich syncen.
        // Bei jedem Fehler bleibt er ungeachtet dessen im RAM.
        if(fsync(fd)!=0 && result.ok())result={SyncStage::Sync,errno};
    }
    // Nicht zurueckkehren, solange der Dateideskriptor offen ist.
    if(close(fd)!=0 && result.ok())result={SyncStage::Close,errno};
    return result;
}
