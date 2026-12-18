#include <cassert>
#include <iostream>
#include <esp_heap_caps.h>
#include "HistoryBuffer.h"
int main(){
    HistoryBuffer h;
    mock_heap::allocationLimit()=1024;
    assert(!h.cursorAvailable());
    h.reset(480000,480);
    assert(!h.cursorAvailable() && h.pointAt(0)==nullptr);
    h.add(makeRecord(1000,Measurements{{22,55,980}}));
    assert(h.samples()==1 && h.at(0,0).mean()==22); // graph still works
    mock_heap::allocationLimit()=1024*1024;
    h.reset(480000,480);
    assert(h.cursorAvailable() && h.pointAt(0)==nullptr);
    h.add(makeRecord(1000,Measurements{{24,56,981}}));
    assert(h.pointAt(0) && h.pointAt(0)->sample.value[0]==24);
    std::cout<<"Cursor-RAM: delayed allocation, graceful memory failure, retry on new history OK.\n";
}
