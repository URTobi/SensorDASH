#pragma once
#include "FS.h"
#include <map>
#include <string>
#define CARD_NONE 0
class MockSD {
    std::map<std::string,std::shared_ptr<std::vector<uint8_t>>> files_;
public:
    bool pins4=true,pins1=true,mount4=true,mount1=true,present=true;
    bool formatted=false,mounted=false,strictMount=false,endFails=false,endWithOpenFiles=false;
    int openCalls=0;
    int attempts=0,endCalls=0;
    bool setPins(int,int,int,int,int,int){return pins4;}
    bool setPins(int,int,int){return pins1;}
    bool begin(const char*,bool oneBit,bool format){
        ++attempts;formatted|=format;mounted=oneBit?mount1:mount4;return mounted;
    }
    void end(){
        ++endCalls;
        for(const auto& item:files_)if(item.second.use_count()>1)endWithOpenFiles=true;
        if(!endFails)mounted=false;
    }
    int cardType(){return present && mounted?1:CARD_NONE;}
    size_t fileSize(const char* path) const{
        const auto it=files_.find(path);
        return it==files_.end()?0:it->second->size();
    }
    uint64_t cardSize(){return 32ULL*1024*1024;}
    uint64_t totalBytes(){return cardSize();}
    bool exists(const char* path){return files_.count(path)!=0;}
    File open(const char* path,const char* mode){
        ++openCalls;
        if(strictMount && !mounted)return File();
        if(std::strcmp(mode,FILE_WRITE)==0){
            files_[path]=std::make_shared<std::vector<uint8_t>>();
        }
        auto it=files_.find(path);
        return it==files_.end()?File():File(it->second);
    }
};
extern MockSD SD_MMC;
