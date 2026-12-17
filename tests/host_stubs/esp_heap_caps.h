#pragma once
#include <cstddef>
#include <cstdint>
#include <cstdlib>
constexpr uint32_t MALLOC_CAP_INTERNAL=1,MALLOC_CAP_8BIT=2,MALLOC_CAP_DMA=4,MALLOC_CAP_SPIRAM=8;
namespace mock_heap {
inline size_t& allocationLimit(){static size_t limit=1024u*1024u;return limit;}
}
inline void* heap_caps_malloc(size_t size,uint32_t){
    return size<=mock_heap::allocationLimit()?std::malloc(size):nullptr;
}
inline void heap_caps_free(void* ptr){std::free(ptr);}
inline size_t heap_caps_get_free_size(uint32_t){return mock_heap::allocationLimit();}
inline size_t heap_caps_get_largest_free_block(uint32_t){return mock_heap::allocationLimit();}
