/*
  Copyright (c) NDS Limited 2009

  P R O P R I E T A R Y & C O N F I D E N T I A L

  The copyright of this code and related documentation together with
  any other associated intellectual property rights are vested in
  NDS Limited and may not be used except in accordance with the terms
  of the licence that you have entered into with NDS Limited.
  Use of this material without an express licence from NDS Limited
  shall be an infringement of copyright and any other intellectual
  property rights that may be incorporated with this material.
*/

/* A type which wraps a semaphore * * semaphore.c * * Copyright (c) 2006-2008, R Oudkerk --- see COPYING.txt */

/*
 Copyright (c) 1998, 1999, 2000 Thai Open Source Software Center Ltd and Clark Cooper
 Permission is hereby granted, free of charge, to any person obtaining a copy of this software and associated documentation files (the "Software"),
 to deal in the Software without restriction, including without limitation the rights to use, copy, modify, merge, publish, distribute, sublicense, i
 and/or sell copies of the Software, and to permit persons to whom the Software is furnished to do so, subject to the following conditions:
 The above copyright notice and this permission notice shall be included in all copies or substantial portions of the Software.

 THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
 FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER LIABILITY,
 WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE SOFTWARE.
*/


#include <assert.h>
#include <stdarg.h>
#include <stdio.h>
#include <unistd.h>
#include <stdlib.h>
#include <pthread.h>
#include <sys/select.h>
#include <sys/semaphore.h>
#include <errno.h>
#include <string.h>
#include <fcntl.h>


#include <time.h>
#include <sys/time.h>
#include <mach/mach_time.h>
#include <mach/clock_types.h>

#include "panos.h"
#include "pan_common.h"


/*==================================================DEFINITIONS==================================================*/



/*===========================================FORWARD FUNCTION DEFINITIONS========================================*/

static void get_time(struct timespec *pTimeObject);
static int sem_timedwait(sem_t *sem, struct timespec *deadline);

/*==============================================PRIVATE ATTRIBUTES================================================*/


/*==============================================PRIVATE FUNCTIONS=================================================*/


static void get_time(struct timespec *pTimeObject)
{
	uint64_t now;
	mach_timebase_info_data_t info;

	mach_timebase_info(&info);
	now = mach_absolute_time();
	now *= (info.numer / info.denom);
	pTimeObject->tv_sec = now * 1e-9; 
	pTimeObject->tv_nsec = now - ((pTimeObject->tv_sec)*1e9);

}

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

/*==============================================PUBLIC FUNCTIONS==================================================*/

											/*=======SEMAPHORE==========*/

/* Let the user choose the name so that we don't have to internally manage names; We don't allow
 * other flags than O_CREAT | O_EXCL, with full permissions.
 */
int PANOS_SEM_Create(PANOS_SEM_t *semObject, const char *sem_name, unsigned int count)
{

	int ret = 0;

	assert(semObject);

	do {
		/* O_EXCL can be used only jointly with O_CREAT */
		semObject->pSem = sem_open(sem_name,  O_EXCL | O_CREAT, (S_IRWXU | S_IRWXG | S_IRWXO) , count);
		/* If errno returns EEXIST, destroy the semaphore, if not this a real error */
		if (SEM_FAILED == semObject->pSem) {
			if (EEXIST == errno) {
				assert(0 == sem_unlink(sem_name));
				/* Now that the semaphore has been destroyed, open it again. */
				semObject->pSem = sem_open(sem_name, O_CREAT, (S_IRWXU | S_IRWXG | S_IRWXO), count);
			}
		}
		if (SEM_FAILED == semObject->pSem) {
			ret = -1;
			break;
		}
		/* Save the semaphore name; used in the destroy */
		semObject->sem_name = (char *) sem_name;
	}while(0);

	return ret;
}

int PANOS_SEM_Destroy(PANOS_SEM_t *semObject)
{
	int ret;
	 
	ret = sem_close(semObject->pSem);
	if (0 == ret) {
		(void)sem_unlink(semObject->sem_name);
	}
	return ret;
}

int PANOS_SEM_Wait(PANOS_SEM_t *semObject)
{
	return sem_wait(semObject->pSem);

}

int PANOS_SEM_TimedWait(PANOS_SEM_t *semObject, uint32_t ms)
{
	struct timespec timeout;

	if (0 == ms) {
		return sem_wait(semObject->pSem);
	}
	(void)get_time((void *)(&timeout));
	timeout.tv_sec += ms;

	return sem_timedwait(semObject->pSem, &timeout);
}

int PANOS_SEM_Post(PANOS_SEM_t *semObject)
{
	return sem_post(semObject->pSem);
}

int PANOS_SEM_Getvalue(PANOS_SEM_t *semObject, int *pCount)
{
	return sem_getvalue(semObject->pSem, pCount);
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
	get_time(pTimeObject);
}

void PANOS_TIME_GetRTC(struct timespec *pTimeObject)
{
	get_time(pTimeObject);
}

/* for memory allocation only (see ios_panos.h) */
size_t __size_with_minimum(size_t size)
{
	return ((size>=4) ? size : 4);
}
size_t __nelems_with_minimum(size_t nelems)
{
	return ((nelems>0) ? nelems : 1);
}

