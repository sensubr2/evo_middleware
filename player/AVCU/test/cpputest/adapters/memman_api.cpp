extern "C" {
   #include "memman_api.h"
}

#include <cstdlib>
#include <stdint.h>

void *MEMMAN_API_AllocStaticP(MEMMAN_API_MemoryPoolHandle *pool, uint32_t size)
{
    return malloc(sizeof(uint8_t) * size);
}

SYSTEM_STATUS MEMMAN_API_FreeStaticP(MEMMAN_API_MemoryPoolHandle *pool, void *ptr)
{
    free(ptr);

    return MEMMAN_API_STATUS_OK;
}

void* MEMMAN_API_CallocStaticP(MEMMAN_API_MemoryPoolHandle * pool,
                               uint32_t nbelem, uint32_t size)
{
	return calloc(nbelem, size);
}

SYSTEM_STATUS  MEMMAN_API_MemoryPoolCreateFixedSizeP(
                            MEMMAN_API_MemoryPoolHandle **pool,
                            char *name,
                            void *baseAddr,
                            size_t maxSize)
{
    return MEMMAN_API_STATUS_FAILURE;
}
