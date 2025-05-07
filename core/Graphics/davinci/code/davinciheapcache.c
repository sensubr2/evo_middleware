/* *****************************************************************************************************

    N D S (c) 2010   L t d

  Project:          daVinci CDI
  Component:        daVinci Graphics Library for CDI Builds
  CVS Module        middleware/davinciCDI
  Author            Isha Dave  
  Description       This file has the implementation of Graphics module memory partition  for the cache
******************************************************************************************************* */

#include "type.h"
#include "apitype.h"
#include "api_cmm.h"
    
#include "davinciconfig.h"
#include "davinciapi.h"
#include "davinciheap.h"
#include "davinciheapcache.h"

static PARTITION_TAG davinciCachePartitionTag = NULL;

#ifdef DAVINCI_DEBUG_HEAP_STATS
#define CACHE_HEAP_STATS daVinciHeapCache_stats()

static void daVinciHeapCache_stats(void)
{
    CMM_STATS stats = { 0 };
            
    APIMemoryGetStatsInPartition(davinciCachePartitionTag, &stats);    

    DBG((CVR_FRQ, MOD_MEM, "Iframe Cache usage: %d", (GRAPHICS_IFRAME_CACHE_SIZE -stats.total_free_memory)));
}
#else
#define CACHE_HEAP_STATS
#endif

DAVINCI_MEM_HANDLE daVinciHeapCache_AllocateMoveableBlock(int size, int user)
{
    MEMORY_TAG tag = NULL;
    int32_t status = ERR_DAVINCI_FAILED;

    status = APIMemoryRequestInPartition(davinciCachePartitionTag, &tag, NO_DISCARD, size);

    if (status != OK)
    {
        tag = INVALID_DAVINCI_MEM_HANDLE;    
        DBG((CVR_ERR, MOD_MEM, "Iframe Cache: daVinciHeapCache_AllocateMoveableBlock(%d) failed", size));
        CACHE_HEAP_STATS;
    }
    return (DAVINCI_MEM_HANDLE) tag;
}

int32_t daVinciHeapCache_ReleaseMoveableBlock(DAVINCI_MEM_HANDLE h)
{
    int32_t status = ERR_DAVINCI_FAILED; 
    status = APIMemoryReleaseInPartition(davinciCachePartitionTag,(MEMORY_TAG *) &h);    
    return status;
}

void *daVinciHeapCache_Lock(DAVINCI_MEM_HANDLE h)
{
    void *ret = NULL;    
    APIMemoryLockInPartition(davinciCachePartitionTag, (MEMORY_TAG) h, &ret);    
    return ret;
}

int32_t daVinciHeapCache_Unlock(DAVINCI_MEM_HANDLE h)
{
    int32_t status = ERR_DAVINCI_FAILED;
    status = APIMemoryUnlockInPartition(davinciCachePartitionTag, (MEMORY_TAG) h);    
    return status;
}

void daVinciHeapCache_Init(int  size, void *base_addr)
{
    APIPartitionRequest(&davinciCachePartitionTag, size, base_addr);     
}

void daVinciHeapCache_Shutdown(void)
{
    APIPartitionRelease(davinciCachePartitionTag);   
}

int32_t daVinciHeapCache_GetFreeMemory(uint32_t *free_mem)
{
    int32_t status = ERR_DAVINCI_BADPARAM;
    CMM_STATS stats = { 0 };
    
    if (free_mem != NULL && davinciCachePartitionTag != NULL)
    {
        status = APIMemoryGetStatsInPartition(davinciCachePartitionTag, &stats);
        *free_mem = stats.total_free_memory;        
    }
    return status;
}

int32_t daVinciHeapCache_GetTotalMemory(uint32_t *total_mem)
{
    int32_t status = ERR_DAVINCI_BADPARAM;
    
    if (total_mem != NULL)
    {
        *total_mem = GRAPHICS_IFRAME_CACHE_SIZE;
        status = OK;
    }
    return status;
}

int32_t daVinciHeapCache_GetUnfragMemory(uint32_t * unfrag_mem)
{
    int32_t status = ERR_DAVINCI_BADPARAM;
    CMM_STATS stats = { 0 };
    
    if (davinciCachePartitionTag != NULL && unfrag_mem != NULL)
    {
        status = APIMemoryGetStatsInPartition(davinciCachePartitionTag, &stats);
        *unfrag_mem = stats.unfrag_memory;
    }
    return status;
}

