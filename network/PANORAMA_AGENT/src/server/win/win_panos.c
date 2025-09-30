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
#include <assert.h>
#include <stdarg.h>
#include <string.h>

#include "panos.h"
#include "pan_common.h"

#include "pan_utils.h"

void PANOS_TIME_GetMonotonic(struct timespec *pTimeObject)
{
	(void) clock_gettime(0, pTimeObject);
}

void PANOS_TIME_GetRTC(struct timespec *pTimeObject)
{
	(void) clock_gettime(0,  pTimeObject);
}

time_t PANOS_TIME_GetTime(void)
{
	time_t t;
	time(&t);
	return t;
}



											/*=======SEMAPHORE==========*/
#define CreateSemaphore CreateSemaphoreW
__declspec(dllimport) HANDLE __stdcall CreateSemaphore(int, uint32_t, uint32_t, void*);
__declspec(dllimport) bool __stdcall CloseHandle(HANDLE);
__declspec(dllimport) bool __stdcall WaitForSingleObject(HANDLE, uint32_t);
__declspec(dllimport) bool __stdcall ReleaseSemaphore(HANDLE, uint32_t, uint32_t);
__declspec(dllimport) unsigned long __stdcall GetTickCount(void);


int PANOS_SEM_Create(PANOS_SEM_t *semObject, const char *sem_name, unsigned int count)
{
	PANOS_DECLARE_FUNCTION("PANOS_SEM_Create");
	assert(semObject);
	PANOS_LOG_INFO("calling create semaphore(NULL, %d, 10, %s)", count, sem_name);

	semObject->sem = CreateSemaphore( 
			NULL,           // default security attributes
			count, 			// initial count
			10,  		// maximum count
			sem_name);          // unnamed semaphore

	PANOS_LOG_INFO("returning %d", semObject->sem);
	return 0;
}

int PANOS_SEM_Destroy(PANOS_SEM_t *semObject)
{
	return CloseHandle(semObject->sem);
}

int PANOS_SEM_Wait(PANOS_SEM_t *semObject)
{
	bool tmp;
	PANOS_DECLARE_FUNCTION("PANOS_SEM_Wait");
	PANOS_LOG_INFO("waiting for %d", semObject->sem);
	tmp= WaitForSingleObject( 
			semObject->sem,   // handle to semaphore
			0xFFFFFFFF);         	  // zero-second time-out interval
	
	PANOS_LOG_INFO("returning %d", tmp);
	return tmp;
}

int PANOS_SEM_TimedWait(PANOS_SEM_t *semObject, uint32_t ms)
{
	return WaitForSingleObject( 
			semObject->sem,   // handle to semaphore
			ms);         	  // zero-second time-out interval
}

int PANOS_SEM_Post(PANOS_SEM_t  *semObject)
{
	bool tmp;
	PANOS_DECLARE_FUNCTION("PANOS_SEM_Post");
	PANOS_LOG_INFO("releasing %d", semObject->sem);
	tmp = !ReleaseSemaphore( 
			semObject->sem,  // handle to semaphore
			1,           	 // increase count by one
			NULL) ;

	PANOS_LOG_INFO("returning %d", tmp);
	return tmp;
}


int PANOS_SEM_Getvalue(PANOS_SEM_t *semObject, int *pCount)
{
	return ReleaseSemaphore( 
			semObject->sem,  // handle to semaphore
			0,           	 // increase count by one
			pCount) ;
}

#undef assert
extern void _CdiAssert (void *expression, void *sourceFileName, unsigned sourceLineNumber)
{
	if(!expression) abort();
}

uint32_t adler32 (uint32_t adler, const char *buf, uint32_t len)
{
	return 0;
}

void unsetenv(const char * var){
	static char tmp[256];
	snprintf(tmp, sizeof(tmp), "%s=", var);
	putenv(tmp);
}

struct tm *gmtime_r(const time_t *timep, struct tm *result)
{
	memcpy(result,gmtime(timep), sizeof(struct tm));
}
#include <systemconfig.h>

const char* SYSTEMCONFIG_GetStatusString(SYSTEM_STATUS status)
{
	return "";
}


SYSTEM_STATUS SYSTEMCONFIG_GetStringValue(  SYSTEMCONFIG_HANDLE handle,
		const char *section,
		const char *keyword,
		uint32_t *buffer_len,
		char *buffer)
{
	return SYSTEMCONFIG_STATUS_NOT_OK;
}

SYSTEM_STATUS SYSTEMCONFIG_GetBooleanValue( SYSTEMCONFIG_HANDLE handle,
                                            const char *section,
                                            const char *keyword,
                                            bool *value)
{
	return SYSTEMCONFIG_STATUS_NOT_OK;
}

SYSTEM_STATUS SYSTEMCONFIG_GetIntegerValue( SYSTEMCONFIG_HANDLE handle,
                                            const char *section,
                                            const char *keyword,
                                            uint32_t *value)
{
	return SYSTEMCONFIG_STATUS_NOT_OK;
}

SYSTEM_STATUS SYSTEMCONFIG_CloseFile(SYSTEMCONFIG_HANDLE handle)
{
	return SYSTEMCONFIG_STATUS_OK;
}

SYSTEM_STATUS SYSTEMCONFIG_OpenFile(const char *filename,
                                    SYSTEMCONFIG_HANDLE *handle)
{
	return SYSTEMCONFIG_STATUS_OK;
}

size_t strnlen(const char *s, size_t maxlen)
{
	int i;
	for (i=0; i<maxlen && s[i]; i++);
	return i;
}

int clock_gettime (clockid_t cit, struct timespec * tv)
{
	static unsigned long start = 0;
	unsigned long ret;
	if (0 == start)
	{
		start = GetTickCount();
	}
	ret = GetTickCount() - start;
	tv->tv_sec = (long)time(NULL);
	tv->tv_nsec = (ret % 1000)*1000;
	return 0;
}
