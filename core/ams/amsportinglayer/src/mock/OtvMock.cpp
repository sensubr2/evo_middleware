#include <stdafx.h>
#define __wtypes_h__

#include <stdio.h>
#include <stdarg.h>
#include <string.h> 

#include <amsportinglayer/inc/Timer.h>
#include "amsQueue.h"

typedef void (*taskMain) (void* b);
opentv_pid_t AmsQueue::amsTaskPid_ = 0;

BMOCK_METHOD(int,AmsQueue, CreateTask, 2, (IN_PTR(taskMain, t), IN(unsigned char,priority)))
BMOCK_VOID_METHOD(AmsQueue,PendPayload,1,(RAW_MEM(OUT,char *,payload,MAX_AMS_DESC_SIZE)))
BMOCK_VOID_METHOD(AmsQueue,PostPayload,2,(RAW_MEM(IN,unsigned char *,payload,MAX_AMS_DESC_SIZE), IN(unsigned short, len)))
BMOCK_METHOD(unsigned short,AmsQueue,GetNetworkId,0,())


BMOCK_METHOD(long,AmsTimer,GetCurrTime,0,())

unsigned long AmsTimer::Start(int sec, TimerInfo info)
{return 0;}
unsigned long AmsTimer::Stop(TimerInfo info)
{return 0;}

BMOCK_VOID_METHOD(AmsTimer,Init,2,(IN_PTR(TimerCallback, t), IN(unsigned long, tag)))

AmsQueue* AmsQueue::GetInstance()
{
	static AmsQueue queue;

	return &queue;
}

void AMS_Memcpy(void *target,void *source,int length) {
	memcpy(target,source,length);
}

void AMS_Memset(void *target, char c, int length)
{
	memset(target, c, length);
}

int AMS_Sprintf(char *buffer, const char *format, ...)
{
	int result;
	va_list list_t;
	va_start( list_t, format );
	result = vsprintf( buffer, format, list_t );
	va_end( list_t );
	return result;
}
/****************************************************
*
****************************************************/
size_t AMS_Strlen(const char *str)
{
	return strlen( str );
}
