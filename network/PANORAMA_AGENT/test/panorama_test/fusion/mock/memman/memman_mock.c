#include <stdlib.h>

#include "memman_api.h"

SYSTEM_STATUS MEMMAN_API_Init(void)
{
    return MEMMAN_API_STATUS_OK;
}

SYSTEM_STATUS MEMMAN_API_MemoryPoolCreateP(MEMMAN_API_MemoryPoolHandle **pool,
                                           char *name, uint32_t flags, void *baseAddr,
                                           uint32_t initialSize, uint32_t chunkSize,
                                           uint32_t maxSize)
{
    static void * handle=1;
    *pool = handle;
    handle++;
    return MEMMAN_API_STATUS_OK;
}

#ifdef MEMMAN_FORCE_ALLOC_DEBUG
void *MEMMAN_API_AllocStaticPDebug(MEMMAN_API_MemoryPoolHandle *pool, uint32_t size, const char *client, const char *file, int32_t line)
{
    return malloc(size);
}

void *MEMMAN_API_ReallocStaticPDebug(MEMMAN_API_MemoryPoolHandle *pool, void *ptr, uint32_t askedSize, const char *client, const char *file, int32_t line)
{
    return realloc(ptr,askedSize);
}

void *MEMMAN_API_CallocStaticPDebug(MEMMAN_API_MemoryPoolHandle *pool, uint32_t nbElem, uint32_t size, const char *client, const char *file, int32_t line)
{
    return calloc(nbElem, size);
}

SYSTEM_STATUS MEMMAN_API_FreeStaticPDebug(MEMMAN_API_MemoryPoolHandle *pool, void *ptr, const char *client, const char *file, int32_t line)
{
    free(ptr);
    return MEMMAN_API_STATUS_OK;
}

void *MEMMAN_API_AllocStaticAlignPDebug(MEMMAN_API_MemoryPoolHandle *pool, uint32_t size, uint32_t align, const char *client, const char *file, int32_t line)
{
    return malloc(size);
}

SYSTEM_STATUS MEMMAN_API_MemoryPoolGetNameP(MEMMAN_API_MemoryPoolHandle *pool, char *dst)
{
    strcpy(dst, "<Pool name>");
}

MEMMAN_API_Allocator *MEMMAN_API_CreateAllocatorPDebug(MEMMAN_API_MemoryPoolHandle *pool,
        uint32_t elemSize, uint32_t elemNumber, uint32_t numberIncrement,
        const char *client, const char *file, int32_t line)
{
	return (MEMMAN_API_Allocator*)elemSize;
}
void *MEMMAN_API_AllocElementPDebug(MEMMAN_API_MemoryPoolHandle *pool,
        MEMMAN_API_Allocator *theAllocator,
        const char *client, const char *file, int32_t line)
{
	return malloc((size_t)theAllocator);
}

SYSTEM_STATUS MEMMAN_API_FreeElementP(MEMMAN_API_MemoryPoolHandle *pool,
                      MEMMAN_API_Allocator *theAllocator, void *theElement)
{
	free(theElement);
}

SYSTEM_STATUS MEMMAN_API_DestroyAllocatorP(MEMMAN_API_MemoryPoolHandle *pool,
                           MEMMAN_API_Allocator *theAllocator)
{
    return MEMMAN_API_STATUS_OK;
}
#else

SYSTEM_STATUS MEMMAN_API_FreeStaticP(MEMMAN_API_MemoryPoolHandle *pool, void *ptr)
{
    free(ptr);
    return MEMMAN_API_STATUS_OK;
}

void *MEMMAN_API_CallocStaticP(MEMMAN_API_MemoryPoolHandle *pool,uint32_t nbelem, uint32_t size)
{
    return calloc(nbelem, size);
}

void *MEMMAN_API_ReallocStaticP(MEMMAN_API_MemoryPoolHandle *pool, void *ptr, uint32_t askedSize)
{
    return realloc(ptr,askedSize);
}

void *MEMMAN_API_AllocStaticP(MEMMAN_API_MemoryPoolHandle *pool, uint32_t size)
{
    return malloc(size);
}

void *MEMMAN_API_AllocStaticAlignP(MEMMAN_API_MemoryPoolHandle *pool, uint32_t size, uint32_t align)
{
    return malloc(size);
}
#endif


SYSTEM_STATUS MEMMAN_API_MemoryPoolDestroyP(MEMMAN_API_MemoryPoolHandle *pool)
{
    return MEMMAN_API_STATUS_OK;
}

SYSTEM_STATUS MEMMAN_API_Term()
{
    return MEMMAN_API_STATUS_OK;
}

SYSTEM_STATUS MEMMAN_API_CheckMemoryP(MEMMAN_API_MemoryPoolHandle *pool, uint32_t flags)
{
    return MEMMAN_API_STATUS_OK;
}


void MEMMAN_API_GetFreeBlockInfoP(MEMMAN_API_MemoryPoolHandle *pool, uint32_t *sizeMaxBlock,
                  uint32_t *nbBlockFree)
{
    abort();
}

uint32_t MEMMAN_API_GetMemorySizeP(MEMMAN_API_MemoryPoolHandle *pool, MEMMAN_API_MemInfo infoType)
{
    return 0;
}

SYSTEM_STATUS MEMMAN_API_GetStaticBlockSizeP(MEMMAN_API_MemoryPoolHandle * pool, void *ptr, uint32_t * size)
{
    abort();
}
