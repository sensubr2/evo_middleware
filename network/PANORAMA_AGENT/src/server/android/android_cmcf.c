/*
   Copyright (c) NDS Limited 2009

   P R O P R I E T A R Y  & C O N F I D E N T I A L

   The copyright of this code and related documentation together with
   any other associated intellectual property rights are vested in
   NDS Limited and may not be used except in accordance with the terms
   of the licence that you have entered into with NDS Limited.
   Use of this material without an express licence from NDS Limited
   shall be an infringement of copyright and any other intellectual
   property rights that may be incorporated with this material.
 */

/*===========================================================================*\
  Fusion OS to MHA OS porting layer implementation
  \*===========================================================================*/

/*****************************************************************************\
  Include files
  \*****************************************************************************/
#include <string.h>
#include <stdarg.h>
#include <pthread.h>
#include <unistd.h>

#include "memman_api.h"
#include "diag_log.h"
#include "systemutil_thread.h"
#include "pan_err.h"
#include "panos.h"

#ifdef ANDROID
#include <android/log.h>
#endif

/*****************************************************************************\
  Definitions
  \*****************************************************************************/

/*****************************************************************************\
  Functions prototypes
  \*****************************************************************************/

/*****************************************************************************\
  Functions implementation
  \*****************************************************************************/

/*****************************************************************************\
  Memory management API
  \*****************************************************************************/

static void *MhwMemReallocStatic(void *ptr,  int size);
static int   MhwMemFreeStatic(void *ptr);
static void *MhwMemCAllocStatic(int count, int size);



static void *MhwMemReallocStatic(void *ptr, int size)
{
	return realloc(ptr, size);
}

static void *MhwMemCAllocStatic(int count, int size)
{
	return calloc(count, size);
}

static int MhwMemFreeStatic(void *ptr)
{
	free(ptr);
	return 0;
}

#if 1
#undef MEMMAN_API_AllocStatic
#undef MEMMAN_API_FreeStatic
#undef MEMMAN_API_ReallocStatic
#undef MEMMAN_API_CallocStaticP
#undef MEMMAN_API_AllocStaticP
#undef MEMMAN_API_FreeStaticP
#undef MEMMAN_API_MemoryPoolCreateP
#undef MEMMAN_API_MemoryPoolDestroyP
#undef MEMMAN_API_ReallocStaticP
#endif

/*-----------------------------------------------------------------*/
SYSTEM_STATUS MEMMAN_API_Init(void)
{
	return MEMMAN_API_STATUS_OK;
}
/*-----------------------------------------------------------------*/
SYSTEM_STATUS MEMMAN_API_Term(void)
{
	return MEMMAN_API_STATUS_OK;
}
/*-----------------------------------------------------------------*/
SYSTEM_STATUS MEMMAN_API_CheckMemoryP(MEMMAN_API_MemoryPoolHandle *pool, int32_t flags)
{
	return MEMMAN_API_STATUS_OK;
}
SYSTEM_STATUS MEMMAN_API_MemoryPoolDestroyP(MEMMAN_API_MemoryPoolHandle *pool)
{
	return MEMMAN_API_STATUS_OK;
}
#if 0
SYSTEM_STATUS MEMMAN_API_MemoryPoolDestroyPDebug(MEMMAN_API_MemoryPoolHandle *pool)
{
	return MEMMAN_API_STATUS_OK;
}
SYSTEM_STATUS MEMMAN_API_MemoryPoolDestroyPDebug(MEMMAN_API_MemoryPoolHandle *pool, const char *client, const char *file, int32_t line)
{
	return MEMMAN_API_STATUS_OK;
}
#endif
SYSTEM_STATUS MEMMAN_API_MemoryPoolGetNameP(MEMMAN_API_MemoryPoolHandle *pool, char *dst)
{
	snprintf(dst, MEMMAN_API_MAX_POOL_NAME_LEN, "dummy");
	return MEMMAN_API_STATUS_OK;
}
/*-----------------------------------------------------------------*/
uint32_t MEMMAN_API_GetMemorySizeP(MEMMAN_API_MemoryPoolHandle *pool, MEMMAN_API_MemInfo infoType)
{
	return 0;
}

/*=========================================================================================================*/
/*-----------------------------------------------------------------*/
void * MEMMAN_API_AllocStatic (uint32_t size)
{
	return MhwMemCAllocStatic (1U,  size);
}
/*-----------------------------------------------------------------*/
SYSTEM_STATUS MEMMAN_API_FreeStatic (void * ptr)
{
	int int_stat;
	SYSTEM_STATUS stat;

	int_stat = MhwMemFreeStatic (ptr);

	if (!int_stat)
	{
		stat = MEMMAN_API_STATUS_FAILURE;
	}
	else {
		stat = MEMMAN_API_STATUS_OK;
	}

	return stat;
}

/*-----------------------------------------------------------------*/
void *MEMMAN_API_ReallocStatic(void *ptr, uint32_t askedSize)
{
	return MhwMemReallocStatic(ptr, askedSize);
}

void *MEMMAN_API_ReallocStaticP(MEMMAN_API_MemoryPoolHandle *pool, void *ptr, uint32_t askedSize)
{
	return MEMMAN_API_ReallocStatic(ptr, askedSize);
}

/*-----------------------------------------------------------------*/
void *MEMMAN_API_AllocStaticP(MEMMAN_API_MemoryPoolHandle *pool, uint32_t size)
{
	return (MEMMAN_API_AllocStatic(size));
}

/*-----------------------------------------------------------------*/
void *MEMMAN_API_CallocStaticP(MEMMAN_API_MemoryPoolHandle *pool, uint32_t nbElem, uint32_t size)
{
	void * rv = MEMMAN_API_AllocStatic(size*nbElem);
	if(rv)
	{
		memset(rv, 0, size*nbElem);
	}
	return rv;
}

/*-----------------------------------------------------------------*/
SYSTEM_STATUS MEMMAN_API_FreeStaticP(MEMMAN_API_MemoryPoolHandle *pool, void *ptr)
{
	return (MEMMAN_API_FreeStatic(ptr));
}

/*=========================================================================================================*/

/*-----------------------------------------------------------------*/
void * MEMMAN_API_AllocStaticDebug (uint32_t size, const char *client, const char *file, int32_t line)
{
	return MhwMemCAllocStatic (1U,  size);
}
/*-----------------------------------------------------------------*/
SYSTEM_STATUS MEMMAN_API_FreeStaticDebug (void * ptr, const char *client, const char *file, int32_t line)
{
	int int_stat;
	SYSTEM_STATUS stat;

	int_stat = MhwMemFreeStatic (ptr);

	if (!int_stat)
	{
		stat = MEMMAN_API_STATUS_FAILURE;
	}
	else {
		stat = MEMMAN_API_STATUS_OK;
	}

	return stat;
}

/*-----------------------------------------------------------------*/
void *MEMMAN_API_ReallocStaticDebug(void *ptr, uint32_t askedSize, const char *client, const char *file, int32_t line)
{
	return MhwMemReallocStatic(ptr, askedSize);
}

void *MEMMAN_API_ReallocStaticPDebug(MEMMAN_API_MemoryPoolHandle *pool, void *ptr, uint32_t askedSize, const char *client, const char *file, int32_t line)
{
	return MEMMAN_API_ReallocStatic(ptr, askedSize);
}

/*-----------------------------------------------------------------*/
void *MEMMAN_API_AllocStaticPDebug(MEMMAN_API_MemoryPoolHandle *pool, uint32_t size, const char *client, const char *file, int32_t line)
{
	return (MEMMAN_API_AllocStatic(size));
}

/*-----------------------------------------------------------------*/
void *MEMMAN_API_CallocStaticPDebug(MEMMAN_API_MemoryPoolHandle *pool, uint32_t nbElem, uint32_t size, const char *client, const char *file, int32_t line)
{
	void * rv = MEMMAN_API_AllocStatic(size*nbElem);
	if(rv)
	{
		memset(rv, 0, size*nbElem);
	}
	return rv;
}

/*-----------------------------------------------------------------*/
SYSTEM_STATUS MEMMAN_API_FreeStaticPDebug(MEMMAN_API_MemoryPoolHandle *pool, void *ptr, const char *client, const char *file, int32_t line)
{
	return (MEMMAN_API_FreeStatic(ptr));
}

/*-----------------------------------------------------------------*/
SYSTEM_STATUS MEMMAN_API_MemoryPoolCreateP(MEMMAN_API_MemoryPoolHandle **pool,
		char *name, uint32_t flags, void *baseAddr,
		uint32_t initialSize, uint32_t chunkSize,
		uint32_t maxSize)
{
	return MEMMAN_API_STATUS_OK;
}

/*-----------------------------------------------------------------*/

size_t strnlen(const char *s, size_t maxlen);
size_t strnlen(const char *s, size_t maxlen)
{
	int i;
	for (i=0; i<maxlen && s[i]; i++);
	return i;
}

/*****************************************************************************\
  Thread API
  \*****************************************************************************/


/*-----------------------------------------------------------------*/
SYSTEM_STATUS SYSTEMUTIL_CTX_ContextCreate(SYSTEMUTIL_CTX_Context * context,
		SYSTEMUTIL_CTX_AllocMemFunc allocMemFunc,
		SYSTEMUTIL_CTX_FreeMemFunc freeMemFunc,
		SYSTEMUTIL_CTX_PrintMsgFunc printMsgFunc,
		SYSTEMUTIL_CTX_PrintErrFunc printErrFunc)
{
	return SYSTEMUTIL_STATUS_OK;
}

/*-----------------------------------------------------------------*/
SYSTEM_STATUS SYSTEMUTIL_CTX_ContextDestroy(SYSTEMUTIL_CTX_Context  context)
{
	return SYSTEMUTIL_STATUS_OK;
}

/*-----------------------------------------------------------------*/
int MHA_pthread_mutexattr_init(pthread_mutexattr_t *attr);
int MHA_pthread_mutexattr_init(pthread_mutexattr_t *attr)
{
	return 0;
}

/*-----------------------------------------------------------------*/
int MHA_pthread_mutexattr_settype (pthread_mutexattr_t *attr, int type);
int MHA_pthread_mutexattr_settype (pthread_mutexattr_t *attr, int type)
{
	return 0;
}

/*****************************************************************************\
  Miscellaneous APIs
  \*****************************************************************************/


/*-----------------------------------------------------------------*/
SYSTEM_STATUS SYSTEMUTIL_THR_Init(void)
{
	return SYSTEMUTIL_STATUS_OK;
}

/*-----------------------------------------------------------------*/
SYSTEM_STATUS SYSTEMUTIL_THR_Term(void)
{
	return SYSTEMUTIL_STATUS_OK;
}

/*-----------------------------------------------------------------*/
SYSTEM_STATUS SYSTEMUTIL_THR_InitThreadParam(SYSTEMUTIL_THR_Thread_t * thread)
{
	return SYSTEMUTIL_STATUS_OK;
}

/*-----------------------------------------------------------------*/
SYSTEM_STATUS SYSTEMUTIL_THR_SetDetachState(SYSTEMUTIL_THR_Thread_t * thread,
		uint32_t state)
{
	return SYSTEMUTIL_STATUS_OK;
}

/*-----------------------------------------------------------------*/
SYSTEM_STATUS SYSTEMUTIL_THR_SetPriority(SYSTEMUTIL_THR_Thread_t * thread,
		uint32_t priority)
{
	thread->prio = priority;
	return SYSTEMUTIL_STATUS_OK;
}

/*-----------------------------------------------------------------*/
SYSTEM_STATUS SYSTEMUTIL_THR_SetStackSize(SYSTEMUTIL_THR_Thread_t * thread,
		uint32_t stacksize)
{
	return SYSTEMUTIL_STATUS_OK;
}

/*-----------------------------------------------------------------*/
extern void mhap_thread_create(const char *name, uint32_t prio, void *(*start_routine) (void *arg), void *arg);
SYSTEM_STATUS SYSTEMUTIL_THR_Create(SYSTEMUTIL_THR_Thread_t * thread,
		const char *thread_name,
		void *(*start_routine) (void *arg), void *arg,
		SYSTEMUTIL_CTX_Context ctx)
{

	pthread_t tid;
	pthread_create(&tid, NULL, start_routine, arg);

	return SYSTEMUTIL_STATUS_OK;
}

/*-----------------------------------------------------------------*/
SYSTEM_STATUS SYSTEMUTIL_THR_Join(SYSTEMUTIL_THR_Thread_t * thread,
		void **thread_return)
{
	printf(">>>> SYSTEMUTIL_THR_Join sleeping\n");
	sleep(2);
	printf(">>>> SYSTEMUTIL_THR_Join moving on\n");
	return SYSTEMUTIL_STATUS_OK;
}

#ifdef DIAG_DEBUG

#define DIAG_BUF_LEN (256)
static char diagBuf[DIAG_BUF_LEN];

bool __DIAG_LOG_ValidTrace(DIAG_LOG_uiSegmentId_t uiSegmentId, DIAG_CMN_eTraceLevel_t eLevel)
{
	return uiSegmentId ? true : false;
}

static pthread_mutex_t diagMutex = PTHREAD_MUTEX_INITIALIZER;

uint32_t __DIAG_LOG_GetExpandedTraceBufferIdx(const char * puiTraceBuffer, ...)
{
	va_list args;
	va_start (args, puiTraceBuffer);
	pthread_mutex_lock(&diagMutex);
	diagBuf[0] = '\0';
	vsnprintf(diagBuf, sizeof(diagBuf), puiTraceBuffer, args);
	va_end (args);
	return 1;
}

void __DIAG_LOG_FormatAndLogTraceBuffer(DIAG_LOG_uiSegmentId_t uiSegmentId, char * pFileName, char * pFunction, uint32_t uiLine, DIAG_CMN_eTraceLevel_t eTraceLevel, uint32_t uiBufferIndex)
{
	struct timespec cur_time;
	uint32_t okLevels = DIAG_CMN_TRACE_FATAL|DIAG_CMN_TRACE_ERROR|DIAG_CMN_TRACE_INFO|DIAG_CMN_TRACE_EVENT|DIAG_CMN_TRACE_ASSERT|DIAG_CMN_TRACE_WARN;

	if(uiSegmentId && (eTraceLevel&okLevels)) {
		PANOS_TIME_GetRTC(&cur_time);
		
#ifdef ANDROID
        __android_log_print(ANDROID_LOG_INFO, "PAN", "[thr=0x%x][%s:%u:%s] %s", pthread_self(), pFileName, uiLine, pFunction, diagBuf);
#else
		printf("[PAN ^%.10u.%.6u][thr=0x%x][%s:%u:%s] %s\n", cur_time.tv_sec, (cur_time.tv_nsec)/1000, pthread_self(), pFileName, uiLine, pFunction, diagBuf); 
#endif
	}
	pthread_mutex_unlock(&diagMutex);

}

SYSTEM_STATUS	__DIAG_LOG_RegisterTraceSegment(const char * pSegmentName, uint32_t uiSegmentLength, DIAG_CMN_tRPCTable_t * ptRPCTable, DIAG_LOG_uiSegmentId_t * SegmentId)
{
	if(!strcmp(pSegmentName, "PAN"))
	{
#ifdef ANDROID
		__android_log_print(ANDROID_LOG_INFO, "PAN","[PAN_DIAG] segment %s is ON\n", pSegmentName ); 
#else
		printf("[PAN_DIAG] segment %s is ON\n", pSegmentName);
#endif
		*SegmentId = 1;
	}
	else if(!strcmp(pSegmentName, "PAN_TEST"))
	{
#ifdef ANDROID
		__android_log_print(ANDROID_LOG_INFO, "PAN","[PAN_DIAG] segment %s is ON\n", pSegmentName ); 
#else
		printf("[PAN_DIAG] segment %s is ON\n", pSegmentName);
#endif
		*SegmentId = 2;
	}
	else{
#ifdef ANDROID
		__android_log_print(ANDROID_LOG_INFO, "PAN","[PAN_DIAG] segment %s is OFF\n", pSegmentName ); 
#else
		printf("[PAN_DIAG] segment %s is OFF\n", pSegmentName);
#endif
		*SegmentId = 0;
	}
	return DIAG_LOG_STATUS_SUCCESS;
}



SYSTEM_STATUS	__DIAG_LOG_Init(void)
{
	return DIAG_LOG_STATUS_SUCCESS;
}

SYSTEM_STATUS	__DIAG_LOG_Term(void)
{
	return DIAG_LOG_STATUS_SUCCESS;
}

SYSTEM_STATUS	__DIAG_LOG_SetTraceSettings(DIAG_LOG_uiSegmentId_t uiSegmentId, uint32_t uiTraceBitPattern)
{
	return DIAG_LOG_STATUS_SUCCESS;
}

SYSTEM_STATUS	__DIAG_LOG_UnregisterTraceSegment(DIAG_LOG_uiSegmentId_t uiSegmentId)
{
	return DIAG_LOG_STATUS_SUCCESS;
}

SYSTEM_STATUS	__DIAG_LOG_FormatTraceSegment(DIAG_LOG_uiSegmentId_t uiSegmentId, const char * pProcessName, const char * pModuleName, const char * pFormat)
{
	return DIAG_LOG_STATUS_SUCCESS;

}
#endif


