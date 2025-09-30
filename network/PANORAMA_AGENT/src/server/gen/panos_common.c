/*
Copyright (c) NDS Limited 2006-2011

P R O P R I E T A R Y & C O N F I D E N T I A L

The copyright of this code and related documentation together with
any other associated intellectual property rights are vested in
NDS Limited and may not be used except in accordance with the terms
of the licence that you have entered into with NDS Limited.
Use of this material without an express licence from NDS Limited
shall be an infringement of copyright and any other intellectual
property rights that may be incorporated with this material.
*/

#include <sys/time.h>
#ifdef PAN_CC_OS_TIME_GETTIME_POSIX
#include <sys/time.h>
#endif
#include <time.h>
#include <errno.h>

#ifdef PAN_CC_OS_SEM_STDLIB
#include <semaphore.h>
#endif

#ifdef PAN_CC_OS_TIME_SYSTEMTIME
#include "systemtime.h"
#endif

#ifdef PAN_CC_OS_MEM_MEMMAN
#include "memman_api.h"
#endif

#ifdef PAN_CC_OS_MEM_STDLIB
#include <stdlib.h>
#endif 

#include "pan_common.h"
#include "pan_utils.h"
#include "panos_common.h"
#include "pan_conf.h"

#include <string.h>

/*==================================================DEFINITIONS==================================================*/


/*==============================================PUBLIC FUNCTIONS==================================================*/

/*=======SEMAPHORE==========*/


int PANOS_SEM_Create(PANOS_SEM_t *sem, const char *sem_name, unsigned int count)
{
	PANOS_DECLARE_FUNCTION("PANOS_SEM_Create");
	E_CND(sem!= NULL);
	strcpy(sem->sem_name, sem_name);
#ifdef PAN_CC_OS_SEM_STDLIB
	sem->pSem = (sem_t*)PANOS_Alloc(sizeof(sem_t));
	E_CND(sem->pSem);
	(void)sem_init(sem->pSem, 0, count);
#else
		sem->pSem = sem_open(sem->sem_name,  O_EXCL | O_CREAT, (S_IRWXU | S_IRWXG | S_IRWXO) , 0);
		/* If errno returns EEXIST, destroy the semaphore, if not this a real error */
		if (SEM_FAILED == sem->pSem) {
			if (EEXIST == errno) {
				/* Now that the semaphore has been destroyed, open it again. */
				sem->pSem = sem_open(sem->sem_name, O_CREAT, (S_IRWXU | S_IRWXG | S_IRWXO), 0);
			}
		}
		E_CND(SEM_FAILED != sem->pSem);
#endif
E_EXIT:
	return 0;
}

int PANOS_SEM_Destroy(PANOS_SEM_t *sem)
{
	int ret;
#ifdef PAN_CC_OS_SEM_STDLIB
	ret = sem_destroy(sem->pSem);
	PANOS_Free(sem->pSem);	
#else
	ret = sem_close(sem->pSem);
	if (0 == ret) {
		ret = sem_unlink(sem->sem_name);
	}
	sem->pSem=NULL;
#endif
	return ret;
}

int PANOS_SEM_Wait(PANOS_SEM_t *semObject)
{
	return sem_wait(semObject->pSem);
}

#ifndef PAN_CC_OS_SEM_STDLIB
static int sem_timedwait(sem_t *sem, struct timespec *deadline)
{
	unsigned long delay, difference;
	struct timeval now, tvdeadline, tvdelay;

	errno = 0;
	tvdeadline.tv_sec = deadline->tv_sec;
	tvdeadline.tv_usec = deadline->tv_nsec / 1000;

	for (delay = 0 ; ; delay += 1000) {
		/* poll */
		if (sem_trywait(sem) == 0)
			return 0;
		else if (errno != EAGAIN)
			return -1;

		/* get current time */
		if (gettimeofday(&now, NULL) < 0)
			return -1;

		/* check for timeout */
		if (tvdeadline.tv_sec < now.tv_sec ||
				(tvdeadline.tv_sec == now.tv_sec &&
				 tvdeadline.tv_usec <= now.tv_usec)) {
			errno = ETIMEDOUT;
			return -1;
		}

		/* calculate how much time is left */
		difference = (tvdeadline.tv_sec - now.tv_sec) * 1000000 +
			(tvdeadline.tv_usec - now.tv_usec);

		/* check delay not too long -- maximum is 20 msecs */
		if (delay > 20000)
			delay = 20000;
		if (delay > difference)
			delay = difference;

		/* sleep */
		tvdelay.tv_sec = delay / 1000000;
		tvdelay.tv_usec = delay % 1000000;
		if (select(0, NULL, NULL, NULL, &tvdelay) < 0)
			return -1;

		/* TODO: check for signals */

	}

	return 0;
}
#endif

int PANOS_SEM_TimedWait(PANOS_SEM_t *semObject, uint32_t ms)
{
	struct timespec timeout;

	if (0 == ms) {
		return sem_wait(semObject->pSem);
	}

	PANOS_TIME_GetRTC(&timeout);
	
	PAN_UTILS_AddMsecs(&timeout,ms);

	return sem_timedwait(semObject->pSem, &timeout);
}

int PANOS_SEM_Post(PANOS_SEM_t  *semObject)
{
	return sem_post(semObject->pSem);
}

int PANOS_SEM_Getvalue(PANOS_SEM_t *semObject, int *pCount)
{
	return sem_getvalue(semObject->pSem, pCount);
}

int PANOS_SEM_TryWait(PANOS_SEM_t *semObject)
{
    return sem_trywait(semObject->pSem);
}


/*==========TIME==========*/

#ifdef PAN_CC_OS_TIME_GETTIME_POSIX

void PANOS_TIME_GetMonotonic(struct timespec *pTimeObject)
{
	(void) clock_gettime(CLOCK_MONOTONIC, pTimeObject);
}

void PANOS_TIME_GetRTC(struct timespec *pTimeObject)
{
	(void) clock_gettime(CLOCK_REALTIME, pTimeObject);
}

#endif /* PAN_CC_OS_TIME_GETTIME_POSIX */

#ifdef PAN_CC_OS_TIME_SYSTEMTIME

time_t PANOS_TIME_GetTime(void){
#if (SYSTEMTIME_MIN_YEAR != 1970U)
	#error SYSTEMTIME has changed SYSTEMTIME_MIN_YEAR not to be 1970, need to update fusion_panos.c:PANOS_TIME_GetTime implementation
#endif
	SYSTEM_STATUS status;
	SYSTEMTIME_TIMEDATE systemtime;
	time_t retTime;

	status = SYSTEMTIME_GetTime(&systemtime);
	if (!IS_OK(status)) {
		retTime = (time_t)0; /*it's possible to use 0 as invalid value*/
	}
		else {
	  retTime = (time_t)systemtime;
		}
	return retTime;
}

#endif /* PAN_CC_OS_TIME_SYSTEMTIME */

#ifdef PAN_CC_OS_MEM_MEMMAN

static MEMMAN_API_MemoryPoolHandle *PANORAMA_MWFPool = NULL;

void* _PANOS_Alloc_imp(uint32_t size PANOS_MEM_ARG_D)
{
#if defined MEMMAN_FORCE_ALLOC_DEBUG && defined PAN_CC_MEM_DBG && !(defined PAN_CC_MW_evo) /* TODO E temp workaround, as MEMMAN_FORCE_ALLOC_DEBUG is forced */
    return MEMMAN_API_AllocStaticPDebug(PANORAMA_MWFPool, size, (const char*)0  PANOS_MEM_ARG_P);
#else
    return MEMMAN_API_AllocStaticP(PANORAMA_MWFPool, size);
#endif
}

void* _PANOS_Realloc_imp(void* ptr, uint32_t size PANOS_MEM_ARG_D)
{
#if defined MEMMAN_FORCE_ALLOC_DEBUG && defined PAN_CC_MEM_DBG && !(defined PAN_CC_MW_evo) /* TODO E temp workaround, as MEMMAN_FORCE_ALLOC_DEBUG is forced */
    return MEMMAN_API_ReallocStaticPDebug(PANORAMA_MWFPool, ptr, size, (const char*)0 PANOS_MEM_ARG_P);
#else
    return MEMMAN_API_ReallocStaticP(PANORAMA_MWFPool, ptr, size);
#endif
}

void* _PANOS_CAlloc_imp(uint32_t nb, uint32_t size PANOS_MEM_ARG_D)
{
#if (defined MEMMAN_FORCE_ALLOC_DEBUG) && (defined PAN_CC_MEM_DBG) && !(defined PAN_CC_MW_evo) /* TODO E temp workaround, as MEMMAN_FORCE_ALLOC_DEBUG is forced */
    return MEMMAN_API_CallocStaticPDebug(PANORAMA_MWFPool, nb, size, (const char*)0 PANOS_MEM_ARG_P);
#else
    return MEMMAN_API_CallocStaticP(PANORAMA_MWFPool, nb, size);
#endif
}

SYSTEM_STATUS _PANOS_Free_imp(void *ptr)
{
    return MEMMAN_API_FreeStaticP(PANORAMA_MWFPool, ptr);
}

SYSTEM_STATUS _PANOS_MEM_Init(void)
{
    SYSTEM_STATUS status = PAN_STATUS_OK;
    char poolNameBuf[32];
    const char* poolName = NULL;
    uint32_t size, flags;
    PAN_ATTR_VAL attrVal;

    PANOS_DECLARE_FUNCTION("[MEMMAN]_PANOS_MEM_Init");

    status = MEMMAN_API_Init(); E(status);

    status = PAN_CONF_PreInit_GetAttr(PANMW_ATTR_CODE_S_PAN_SERVER_MEM_POOL__NAME, 
				      &attrVal, poolNameBuf, sizeof(poolNameBuf)); E(status);
    poolName = attrVal.ds.string.buf;

    status = PAN_CONF_PreInit_GetAttr(PANMW_ATTR_CODE_U_PAN_SERVER_MEM_POOL__SIZE,
				      &attrVal, NULL, 0U); E(status);
    size = attrVal.ds.uint32;

    status = PAN_CONF_PreInit_GetAttr(PANMW_ATTR_CODE_U_PAN_SERVER_MEM_POOL__FLAG,
				      &attrVal, NULL, 0U); E(status);
    flags = attrVal.ds.uint32;
    
    status = MEMMAN_API_MemoryPoolCreateP(&PANORAMA_MWFPool, (char*)poolName, flags, NULL,
					  size,2048U,MEMMAN_API_MEMORY_POOL_NO_LIMIT);

    status = PAN_STATUS_OK;

E_EXIT:
    
    return status;
}

void _PANOS_MEM_Term(void)
{
    PAN_UTILS_CheckMemoryPool(PANORAMA_MWFPool, seg_pan, 1);
    (void)MEMMAN_API_MemoryPoolDestroyP(PANORAMA_MWFPool);
    (void)MEMMAN_API_Init();
    PANORAMA_MWFPool = NULL;
}

SYSTEM_STATUS PANOS_GetPrivatePool(MEMMAN_API_MemoryPoolHandle** Pool)
{
	SYSTEM_STATUS	   stat = PAN_STATUS_OK;
  
	PANOS_DECLARE_FUNCTION("PANOS_GetPrivatePool");

	if(PANORAMA_MWFPool != NULL){
		*Pool = PANORAMA_MWFPool;
	}

	else{
		PANOS_LOG_FATAL("The private pool of the server isn't created yet!!!!!\n");
		stat = PAN_STATUS_FAILURE;
	}
	return stat;
}
 
#endif /* PAN_CC_OS_MEM_MEMMAN */

#ifdef PAN_CC_OS_MEM_STDLIB

 static size_t __size_with_minimum(size_t size)
{
	return ((size>=4) ? size : 4);
}
static size_t __nelems_with_minimum(size_t nelems)
{
	return ((nelems>0) ? nelems : 1);
}

void* _PANOS_Alloc_imp(uint32_t size PANOS_MEM_ARG_D)
{
    return malloc(__size_with_minimum(size));
}

void* _PANOS_Realloc_imp(void* ptr, uint32_t size PANOS_MEM_ARG_D)
{
    return realloc(ptr,__size_with_minimum(size));
}

void* _PANOS_CAlloc_imp(uint32_t nb, uint32_t size PANOS_MEM_ARG_D)
{
    return calloc(__nelems_with_minimum(nb),__size_with_minimum(size));
}

SYSTEM_STATUS _PANOS_Free_imp(void *ptr)
{
    if(ptr){
	free(ptr);
    }
    return PAN_STATUS_OK;
}



#endif /* PAN_CC_OS_MEM_STDLIB */
