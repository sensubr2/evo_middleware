#include "abr_wrapper_circular_buffer.hpp"
#include "abr_wrapper_cache_manager.hpp"

using namespace AbrWrapper;

typedef struct {
    ABR_STREAM_TYPE type;
    uint8_t buffer[20];
    size_t buffer_size;
    CircularBuffer * pCircularBuffer;
    CacheManager * pCacheManager;
} MOCK_INSTANCE_TRACKER;

extern porting::vector<MOCK_INSTANCE_TRACKER> * g_mockInstanceTrackers;
