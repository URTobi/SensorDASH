#pragma once
#include <deque>
#include <vector>
#include <cstring>
#include <new>
struct MockQueue {
    unsigned length,itemSize;
    std::deque<std::vector<uint8_t>> items;
    MockQueue(unsigned l,unsigned s):length(l),itemSize(s){}
};
using QueueHandle_t=MockQueue*;
inline QueueHandle_t xQueueCreate(unsigned length,unsigned size){
    return new(std::nothrow) MockQueue(length,size);
}
inline void vQueueDelete(QueueHandle_t queue){delete queue;}
inline int xQueueSend(QueueHandle_t queue,const void* ptr,unsigned){
    if(!queue || queue->items.size()>=queue->length)return 0;
    const auto* bytes=static_cast<const uint8_t*>(ptr);
    queue->items.emplace_back(bytes,bytes+queue->itemSize);return pdTRUE;
}
inline int xQueueReceive(QueueHandle_t queue,void* ptr,unsigned){
    if(!queue || queue->items.empty())return 0;
    std::memcpy(ptr,queue->items.front().data(),queue->itemSize);
    queue->items.pop_front();return pdTRUE;
}
inline unsigned uxQueueMessagesWaiting(QueueHandle_t queue){
    return queue?unsigned(queue->items.size()):0;
}
