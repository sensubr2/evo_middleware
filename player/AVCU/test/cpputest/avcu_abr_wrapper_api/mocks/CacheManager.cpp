#include "CppUTestExt/MockSupport.h"

#include "instanceTracking.hpp"

#include "abr_wrapper_cache_manager.hpp"

using namespace AbrWrapper;

CacheManager::CacheManager(porting::string cacheFolder,
                    CircularBuffer * buffer,
                    WorkerController * workerController,
                    ABR_STREAM_TYPE type,
                    CacheFileSystemAccessor* fsAccessor,
                    bool isDownload)
{
    mock("cm").actualCall("CacheManager")
        .withStringParameter("cacheFolder", cacheFolder.c_str())
        .withParameter("type", type);

    bool foundBuffer = false;
    porting::vector<MOCK_INSTANCE_TRACKER>::iterator it = g_mockInstanceTrackers->begin();
    for (;
            it != g_mockInstanceTrackers->end();
            it++)
    {
        if (it->pCircularBuffer == buffer) {
            it->pCacheManager = this;
            foundBuffer = true;
            break;
        }
    }
    CHECK_TRUE(foundBuffer);
    CHECK_EQUAL(it->type, type);
}

CacheManager::~CacheManager()
{
    mock("cm").actualCall("~CacheManager");
}

// Start a write of data to the cache
// Records the URL of the asset that is starting
// to be cached
void CacheManager::StartCacheWrite(const porting::string & url, uint64_t rangeOffset)
{
    mock("cm").actualCall("StartCacheWrite");
}

// Add data from the circular buffer to the current
// cache entry.
// Prerequisite is a call to StartCacheWrite
uint32_t CacheManager::AddCacheEntry(const CircularBuffer::Allocation& allocation)
{
    mock("cm").actualCall("AddCacheEntry");
    return 0;
}

// Record the end of an asset that is being cached
void CacheManager::EndCacheWrite(WRITE_STATUS writeStatus)
{
    mock("cm").actualCall("EndCacheWrite");
}

// Flush all cached data from circular buffer to disk
// Can be used to free up space in the circular buffer if there
// is not sufficient space to store a downloaded fragment
uint32_t CacheManager::FlushToDisk(bool allow_unaligned_writes)
{
    mock("cm").actualCall("FlushToDisk");
    return 0;
}


void CacheManager::circular_buffer_space_notification()
{
    mock("cm").actualCall("circular_buffer_space_notification");
}
