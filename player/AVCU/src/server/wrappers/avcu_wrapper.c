
#include <stdio.h>
#include "avcu_wrapper.h"

#ifdef AVCU_STANDALONE

SYSTEM_STATUS MEMMAN_API_Init(void)
{
	return 0;
}

SYSTEM_STATUS MEMMAN_API_Term(void)
{
	return 0;
}

void *MEMMAN_API_AllocStaticP(MEMMAN_API_MemoryPoolHandle *pool, uint32_t size)
{
	return malloc(size);
}

SYSTEM_STATUS MEMMAN_API_FreeStaticP(MEMMAN_API_MemoryPoolHandle *pool, void *ptr)
{
	free(ptr);
	return 0;
}

void *MEMMAN_API_ReallocStaticP(MEMMAN_API_MemoryPoolHandle *pool, void *ptr, uint32_t askedSize)
{
	return realloc(ptr, askedSize);
}

SYSTEM_STATUS MEMMAN_API_MemoryPoolCreateP(MEMMAN_API_MemoryPoolHandle **pool,
                                           char *name, uint32_t flags, void *baseAddr,
                                           uint32_t initialSize, uint32_t chunkSize,
                                           uint32_t maxSize)
{
	return 0;
}

/* SYSTEMCONFIG stubs */
SYSTEM_STATUS SYSTEMCONFIG_OpenFile(const char *filename,
                                    SYSTEMCONFIG_HANDLE *handle)
{
	return 0;	
}

SYSTEM_STATUS SYSTEMCONFIG_CloseFile(SYSTEMCONFIG_HANDLE handle)
{
	return 0;	
}


SYSTEM_STATUS SYSTEMCONFIG_GetStringValue(  SYSTEMCONFIG_HANDLE handle,
                                            const char *section,
                                            const char *keyword,
                                            uint32_t *buffer_len,
                                            char *buffer)
{
	return 0;	
}

SYSTEM_STATUS SYSTEMCONFIG_GetIntegerValue( SYSTEMCONFIG_HANDLE handle,
                                            const char *section,
                                            const char *keyword,
                                            uint32_t *value)
{
	if (strcmp(keyword, "AVCU_POOL_FLAGS") == 0)
		*value = 0;
		
	else if (strcmp(keyword, "AVCU_POOL_SIZE") == 0)
		*value = 20*(1024*1024); /* pool size for 20MB */

	else if (strcmp(keyword, "AVCU_HTTP_MAIN_CONTEXT_CHUNK_SIZE") == 0)
		*value = 66560; /* http chunk size for main context 65Kbytes */

	else if (strcmp(keyword, "AVCU_HTTP_SECONDARY_CONTEXT_CHUNK_SIZE") == 0)
		*value = 32768; /* http chunk size for secondary context 32Kbytes */

	else if (strcmp(keyword, "AVCU_EOF_THRESHOLD") == 0)
		*value = 2000; /* EOF threshold */

	else
		return 0xFF;

	return 0;
}



SYSTEM_STATUS DIAG_LOG_Init(void)
{
	return 0;
}

extern SYSTEM_STATUS DIAG_LOG_RegisterTraceSegment(const char * pSegmentName, uint32_t uiSegmentLength, void * ptRPCTable, uint32_t * SegmentId)
{
	return 0;
}


SYSTEM_STATUS SYSTEMUTIL_THR_Init(void)
{
	return 0;
}

SYSTEM_STATUS SYSTEMUTIL_THR_SetProcessName(const char *name, uint32_t length)
{
	return 0;
}

#endif

