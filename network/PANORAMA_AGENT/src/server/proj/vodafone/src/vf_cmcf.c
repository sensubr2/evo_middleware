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

#include "memman_api.h"
#include "diag_log.h"
#include "systemutil_thread.h"
#include "pan_common.h"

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

extern void *MhwMemAllocStatic(unsigned int size);
extern void *MhwMemReallocStatic(void *ptr, unsigned int askedSize);
extern int MhwMemFreeStatic(void *ptr);
extern void * MhwMemAllocStaticAlign(unsigned int size, unsigned int align);
extern void *MhwMemCAllocStatic(unsigned int nbElem, unsigned int elemSize);
extern char *MhwMemStrdupStatic(const char *s);
extern char *MhwMemStrndupStatic(const char *s, unsigned int n);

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
void * MEMMAN_API_AllocStatic (uint32_t size)
{
	return MhwMemCAllocStatic (1U, (unsigned int) size);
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

/*-----------------------------------------------------------------*/
SYSTEM_STATUS MEMMAN_API_MemoryPoolCreateP(MEMMAN_API_MemoryPoolHandle **pool,
										   char *name, uint32_t flags, void *baseAddr,
										   uint32_t initialSize, uint32_t chunkSize,
										   uint32_t maxSize)
{
	return MEMMAN_API_STATUS_OK;
}

/*-----------------------------------------------------------------*/
SYSTEM_STATUS MEMMAN_API_MemoryPoolDestroyP(MEMMAN_API_MemoryPoolHandle *pool)
{
	return MEMMAN_API_STATUS_OK;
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
int MHA_pthread_mutexattr_init(pthread_mutexattr_t *attr)
{
	return 0;
}

/*-----------------------------------------------------------------*/
int MHA_pthread_mutexattr_settype (pthread_mutexattr_t *attr, int type)
{
	return 0;
}

/*****************************************************************************\
 Miscellaneous APIs
\*****************************************************************************/

/*-----------------------------------------------------------------*/
SYSTEM_STATUS SYSTEMUTIL_THR_Sleep (uint32_t sleep_time_in_ms )
{
	int int_stat;
	SYSTEM_STATUS stat;

	int_stat = mhap_sleep((unsigned int)sleep_time_in_ms);

	if (int_stat)
	{
		stat = SYSTEMUTIL_STATUS_FAILED;
	}
	else
	{
		stat = SYSTEMUTIL_STATUS_OK;
	}

	return stat;
}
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
SYSTEM_STATUS SYSTEMUTIL_THR_Create(SYSTEMUTIL_THR_Thread_t * thread,
									const char *thread_name,
									void *(*start_routine) (void *arg), void *arg,
									SYSTEMUTIL_CTX_Context ctx)
{
	mhap_thread_create(thread_name , thread->prio, start_routine, NULL);
	return SYSTEMUTIL_STATUS_OK;
}

/*-----------------------------------------------------------------*/
SYSTEM_STATUS SYSTEMUTIL_THR_Join(SYSTEMUTIL_THR_Thread_t * thread,
											 void **thread_return)
{
	return SYSTEMUTIL_STATUS_OK;
}

#ifdef DIAG_DEBUG
uint32_t xxxDIAG_LOG_RegisterTraceSegment(const char *name, uint32_t nameLen, void *ptr, DIAG_LOG_uiSegmentId_t *id)
{
	*id = 0;
	if(!strcmp("PAN", name))
	{
	*id=1;
	}
	return 0U;
}

int diag_timestamp_strl = 10+1+6; /* sec + '.' + msec */
char* diag_timestamp_str(void)
{
	static char timestamp[32];
	struct timespec cur_time;
	PANOS_TIME_GetRTC(&cur_time);
	sprintf(timestamp, "%.10u.%.6u", cur_time.tv_sec, (cur_time.tv_nsec)/1000);
	return timestamp;
}

#endif

extern void MhwClockGmtime(time_t *timeSecond, struct tm *timeTM);
time_t PANOS_TIME_GetTime(void)
{
	time_t rv;
	MhwClockGmtime(&rv, NULL);
	return rv;
}

