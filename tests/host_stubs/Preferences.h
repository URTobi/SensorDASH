#pragma once
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>
#include <map>
#include <string>
class Preferences {
    static std::map<std::string,std::vector<uint8_t>>& blobs(){
        static std::map<std::string,std::vector<uint8_t>> v;return v;
    }
public:
    bool begin(const char*,bool){return true;}
    void end(){}
    std::size_t getBytesLength(const char* key){return blobs()[key].size();}
    std::size_t getBytes(const char* key,void* dst,std::size_t size){
        auto& blob=blobs()[key];
        if(size!=blob.size() || size==0)return 0;
        std::memcpy(dst,blob.data(),size);return size;
    }
    std::size_t putBytes(const char* key,const void* src,std::size_t size){
        const auto* p=static_cast<const uint8_t*>(src);
        blobs()[key].assign(p,p+size);return size;
    }
};
