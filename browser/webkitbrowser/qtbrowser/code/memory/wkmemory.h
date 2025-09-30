#ifndef _WKMEMORY_H_
#define _WKMEMORY_H_

#ifdef __cplusplus
extern "C" {
#endif

#include <stdio.h>

void* WKMEMORY_Malloc(size_t);
void  WKMEMORY_FreePtr(void** ptr);
void  WKMEMORY_Free(void* ptr);

/* If MultiProcess is enabled we will use Pixmap Memory Management */
#ifdef ENABLE_MULTI_PROCESS
void* WKMEMORY_InitializePixmapMemoryPool(void* basePtr, size_t memSize);
int   WKMEMORY_TerminatePixmapMemoryPool(void* poolHandle);
void* WKMEMORY_AllocatePixmapMemory(void*  poolHandle, size_t size);
void  WKMEMORY_FreePixmapMemory(void*  poolHandle, void *memPtr);
#endif

#ifdef __cplusplus
};
#endif

#endif // _WKMEMORY_H_

