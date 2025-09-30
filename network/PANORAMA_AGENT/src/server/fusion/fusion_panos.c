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

#include "pan_common.h"

#include "systemtime.h"
#include "pan_utils.h"



/*==================================================DEFINITIONS==================================================*/


/*==============================================PUBLIC FUNCTIONS==================================================*/

											/*=======SEMAPHORE==========*/

int PANOS_SEM_Create(PANOS_SEM_t *semObject, const char *sem_name, unsigned int count)
{
	PANOS_DECLARE_FUNCTION("PANOS_SEM_Create");
	int rv = -1;
	E_AB_CND(semObject != NULL);
	rv = sem_init(&(semObject->sem), 0, count);
E_EXIT:
	return rv;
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
	struct timespec timeout;

	if (0 == ms) {
		return sem_wait(&(semObject->sem));
	}

	PANOS_TIME_GetRTC(&timeout);
	
	PAN_UTILS_AddMsecs(&timeout,ms);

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

void PANOS_TIME_GetMonotonic(struct timespec *pTimeObject)
{
	(void) clock_gettime(CLOCK_MONOTONIC, pTimeObject);
}

void PANOS_TIME_GetRTC(struct timespec *pTimeObject)
{
	(void) clock_gettime(CLOCK_REALTIME, pTimeObject);
}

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


