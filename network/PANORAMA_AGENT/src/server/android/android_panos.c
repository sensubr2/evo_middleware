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
#include <semaphore.h>
#include <assert.h>

#include "system_common.h"
#include "pan_err.h"
#include "panos.h"

/*==================================================DEFINITIONS==================================================*/


/*==============================================PUBLIC FUNCTIONS==================================================*/

											/*=======SEMAPHORE==========*/

int PANOS_SEM_Create(PANOS_SEM_t *semObject, const char *sem_name, unsigned int count)
{
	assert(semObject);
	return sem_init(&(semObject->sem), 0, count);
}

int PANOS_SEM_Destroy(PANOS_SEM_t *semObject)
{
	return sem_destroy(&(semObject->sem));
}

int PANOS_SEM_Wait(PANOS_SEM_t *semObject)
{
	return sem_wait(&(semObject->sem));
}

int PANOS_SEM_TimedWait(PANOS_SEM_t *semObject, uint32_t ms)
{
	struct timeval now;
	struct timespec timeout;

	if (0 == ms) {
		return sem_wait(&(semObject->sem));
	}
	gettimeofday(&now, NULL);
	timeout.tv_sec  = now.tv_sec  + 0.001*ms;
	timeout.tv_nsec = now.tv_usec * 1000;
	return sem_timedwait(&(semObject->sem), &timeout);
}

int PANOS_SEM_Post(PANOS_SEM_t  *semObject)
{
	return sem_post(&(semObject->sem));
}

int PANOS_SEM_Getvalue(PANOS_SEM_t *semObject, int *pCount)
{
	return sem_getvalue(&(semObject->sem), pCount);
}

											/*==========TIME==========*/
time_t PANOS_TIME_GetTime(void)
{
	time_t t;
	time(&t);
	return t;
}

void PANOS_TIME_GetMonotonic(struct timespec *pTimeObject)
{
	(void) clock_gettime(CLOCK_REALTIME, pTimeObject);
}

void PANOS_TIME_GetRTC(struct timespec *pTimeObject)
{
	(void) clock_gettime(CLOCK_REALTIME, pTimeObject);
}

/* for memory allocation only (see android_panos.h) */
size_t __size_with_minimum(size_t size)
{
	return ((size>=4) ? size : 4);
}
size_t __nelems_with_minimum(size_t nelems)
{
	return ((nelems>0) ? nelems : 1);
}
