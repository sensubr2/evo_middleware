
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "type.h"
#include "apitype.h"
#include "apigui.h"
#include "davinciapi.h"
#include "api_dvci.h"
#include "api_cmm.h"
#include "wkglue.h"
#include "wkdebug.h"
#include "wkdlcommon.h"
#include "wkdlmalloc.h"
#include "wkmemory.h"

#define WK_DBG(x) WK_MEMORY_DBG(x)


void* WKMEMORY_Malloc(size_t size)
{
    void *memory = (void*) NULL;

#ifdef ENABLE_MULTI_PROCESS
    memory = malloc(size);
#else
    memory = APIMalloc(size);
#endif

    /* All memory to be memset to 0x00 */
    if (memory != NULL) {
        memset(memory, 0x00, size);
    }

    return memory;
}

void WKMEMORY_FreePtr(void** ptr)
{
    if ((ptr != NULL) && (*ptr != NULL)) {
#ifdef ENABLE_MULTI_PROCESS
        free(*ptr);
#else
        APIFree(*ptr);
#endif
        *ptr = NULL;
    }
}

void WKMEMORY_Free(void* ptr)
{
    if (ptr != NULL) {
#ifdef ENABLE_MULTI_PROCESS
        free(ptr);
#else
        APIFree(ptr);
#endif
    }
}

/* If MultiProcess is enabled we will use Pixmap Memory Management */
#ifdef ENABLE_MULTI_PROCESS

void* WKMEMORY_InitializePixmapMemoryPool(void* basePtr, size_t memSize)
{
    void* poolHandle = (void*) NULL;

    WK_DBG(("Initializing Pixmap Memory Pool basePtr [0x%x], size [%d]", (unsigned int) basePtr, memSize));

    if (basePtr != NULL && memSize > 0) {
        poolHandle = create_mspace_with_base(basePtr, memSize, 0);
        if (poolHandle == NULL) {
            WK_ERROR_DBG(("Pixmap Memory Pool Initialization failed"));
        }
    } else {
        WK_ERROR_DBG(("basePtr is NULL or memSize is Invalid [%d]", memSize));
    }

    WK_DBG(("Pixmap Memory Pool Initializated pooHandle [0x%x]", poolHandle));
    return poolHandle;
}

int WKMEMORY_TerminatePixmapMemoryPool(void* poolHandle)
{
    int bytesFreed = 0;

    WK_DBG(("Terminating Pixmap Memory Pool poolHandle [0x%x]", poolHandle));

    if (poolHandle != NULL) {
        bytesFreed = destroy_mspace(poolHandle);
    } else {
        WK_ERROR_DBG(("poolHandle is NULL"));
    }

    WK_DBG(("Pixmap Memory Pool Terminated bytesFreed [%d] Bytes", bytesFreed));
    return bytesFreed;
}

void* WKMEMORY_AllocatePixmapMemory(void*  poolHandle, size_t size)
{
     void* memoryPtr = (void*) NULL;

     if (poolHandle != NULL && size > 0) {
         memoryPtr = mspace_malloc(poolHandle, size);
         if (memoryPtr == NULL) {
             WK_ERROR_DBG(("Pixmap Memory Allocation failed [%d] Bytes", size));
             WK_ERROR_DBG(("Pixmap Memory Usage: Number [%d], Total Size [%lu] bytes", WKGLUE_GetPixmapMemoryUsageCounter(), WKGLUE_GetPixmapMemoryUsageSize()));
         } else {
             memset(memoryPtr, 0x00, size);
         }
     } else {
         WK_ERROR_DBG(("poolHandle is NULL or size is Invalid [%d]", size));
     }

     return memoryPtr;
}

void WKMEMORY_FreePixmapMemory(void*  poolHandle, void *memPtr)
{
     if (poolHandle != NULL && memPtr != NULL) {
         mspace_free(poolHandle, memPtr);
     } else {
        WK_ERROR_DBG(("poolHandle or memPtr is NULL"));
     }
}

#endif /* ENABLE_MULTI_PROCESS */





