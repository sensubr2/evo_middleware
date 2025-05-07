#include <stdafx.h>
#define __wtypes_h__
#include <Framework\EventProcessor.h>
#include <Live\LiveCompactor.h>
#include "amsQueue.h"

BMOCK_CONSTRUCTOR(EventProcessor,0,())
BMOCK_CONSTRUCTOR(Compactor,1,(IN_PTR(EventProcessor *,ep)))
BMOCK_VOID_METHOD(Compactor,Send,1,(IN(char const *,event)))
BMOCK_VOID_METHOD(Compactor,ResetData,0,())

BMOCK_VOID_METHOD(EventProcessor,ProcessEvent,1,(IN(char const *,event)))
//BMOCK_METHOD(unsigned short,AmsQueue,GetNetworkId,0,())

long Compactor::lastDateTimeRec_ = 0;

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

