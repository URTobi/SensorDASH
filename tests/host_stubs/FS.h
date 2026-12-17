#pragma once
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <memory>
#include <vector>
#include <algorithm>
#define FILE_READ "r"
#define FILE_WRITE "w"
class File {
    std::shared_ptr<std::vector<uint8_t>> data_;
    size_t cursor_=0;
public:
    File()=default;
    explicit File(std::shared_ptr<std::vector<uint8_t>> data):data_(data){}
    explicit operator bool() const{return bool(data_);}
    size_t size() const{return data_?data_->size():0;}
    bool seek(size_t offset){if(!data_ || offset>size())return false;cursor_=offset;return true;}
    size_t read(uint8_t* dst,size_t len){
        if(!data_)return 0;
        len=std::min(len,size()-cursor_);
        if(len)std::memcpy(dst,data_->data()+cursor_,len);
        cursor_+=len;return len;
    }
    size_t write(const uint8_t* src,size_t len){
        if(!data_)return 0;
        if(cursor_+len>size())data_->resize(cursor_+len);
        if(len)std::memcpy(data_->data()+cursor_,src,len);
        cursor_+=len;return len;
    }
    void flush(){}
    void close(){data_.reset();}
};
