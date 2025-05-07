#include <stdafx.h>
#define __wtypes_h__
#include <Framework\EventProcessor.h>
#include <Live\LiveCompactor.h>
#include <Config\Config.h>
#include <Framework\notifier.h>
#include <AmsPortingLayer\Timer.h>
#include <SsfMngr\PersistData.h>
#include <SsfMngr\headersCompactor.h>
#include "amsQueue.h"

BMOCK_CONSTRUCTOR(EventProcessor,0,())
BMOCK_CONSTRUCTOR(Compactor,1,(IN_PTR(EventProcessor *,ep)))
BMOCK_VOID_METHOD(Compactor,Send,1,(IN(char const *,event)))
BMOCK_VOID_METHOD(Compactor,ResetData,0,())
BMOCK_VOID_METHOD(Compactor,WriteToMngr,2,(IN(short, len),IN(bool, checkState)))
void Compactor::SetTimeStamp(long timeStamp) {
	timeStamp_ = timeStamp;
}

BMOCK_VOID_METHOD(EventProcessor,ProcessEvent,1,(IN(char const *,event)))
BMOCK_METHOD(unsigned short,AmsQueue,GetNetworkId,0,())
BMOCK_METHOD(long,AmsTimer,GetCurrTime,0,())

SsfMngr::SsfMngr(){}
Config::Config(){}

opentv_pid_t AmsQueue::amsTaskPid_ = 0; 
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

SsfMngr* SsfMngr::GetInstance()
{
	static SsfMngr ssf;

	return &ssf;
}

Config* Config::GetInstance()
{
	static Config cfg;

	return &cfg;
}
