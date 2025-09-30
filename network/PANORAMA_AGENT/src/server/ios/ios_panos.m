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
#include <errno.h>
#include <string.h>
#include <fcntl.h>


#include <time.h>
#include <sys/time.h>
#include <mach/mach_time.h>
#include <mach/clock_types.h>

#include <sys/semaphore.h>
#include "panos.h"
#include "pan_common.h"


/*==================================================DEFINITIONS==================================================*/



/*===========================================FORWARD FUNCTION DEFINITIONS========================================*/

static void get_time(struct timespec *pTimeObject);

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

/*==============================================PUBLIC FUNCTIONS==================================================*/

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


size_t strnlen(const char *s, size_t maxlen)
{
	int i;
	for (i=0; i<maxlen && s[i]; i++);
	return i;
}

