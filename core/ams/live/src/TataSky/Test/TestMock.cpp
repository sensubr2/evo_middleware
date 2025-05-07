#include <stdafx.h>
#define __wtypes_h__

#include <Framework\EventProcessor.h>
#include <Framework\Scheduler.h>
#include <Framework\StateBase.h>
#include <Framework\Compactor.h>
#include <Live\LiveCompactor.h>
#include <Config\Config.h>
#include <AmsPortingLayer\Timer.h>
#include <SsfMngr\PersistData.h>
#include "amsQueue.h"
#include "coreAmsAdapter.h"

namespace std {
	ostream &operator << (ostream &os,const OutBufferBe &) {
		return os;
	}
	istream &operator >> (istream &is,OutBufferBe &) { 
		return is;
	}
	ostream &operator << (ostream &os,const OS_EVENT&) {
		return os;
	}
	istream &operator >> (istream &is,OS_EVENT &) { 
		return is;
	}
}

BMOCK_CONSTRUCTOR(EventProcessor,0,())
Scheduler::Scheduler(){}
Config::Config(){}
PersistData::PersistData(){}
SsfMngr::SsfMngr(){}

long Compactor::lastDateTimeRec_ = 0;




BMOCK_VOID_METHOD(EventProcessor,ProcessEvent,1,(IN(char const *,event)))
BMOCK_VOID_METHOD(EventProcessor,AddCompactor,1,(IN_PTR(Compactor *,cmp)))
BMOCK_VOID_METHOD(Scheduler,StartTimer,3,(IN(int,duration),IN(AmsEvent,evt),IN(unsigned long,tag)))
BMOCK_VOID_METHOD(Scheduler,StopTimer,2,(IN(AmsEvent,evt),IN(unsigned long,tag)))
BMOCK_CONSTRUCTOR(Compactor,1,(IN_PTR(EventProcessor *,ep)))
BMOCK_VOID_METHOD(Compactor,SetTimeStamp,0,())
BMOCK_VOID_METHOD(Compactor,Send,1,(IN(char const *,event)))
BMOCK_VOID_METHOD(Compactor,Write,0,())
BMOCK_VOID_METHOD(Compactor,ResetData,0,())

BMOCK_VOID_METHOD(StateBase,PrintName,1,(IN(const char *,name)))
BMOCK_METHOD(long,AmsTimer,GetCurrTime,0,())

BMOCK_METHOD(OS_STATUS,AmsQueue,PendPayload,3,(OUT(ULONG *,event),RAW_MEM(OUT,OS_PAYLOAD *,payload,sizeof(OS_PAYLOAD)),OUT(USHORT *,payload_size)))
BMOCK_METHOD(OS_EVENT *,AmsQueue,CreateQueue,0,())
BMOCK_METHOD(OS_STATUS ,AmsQueue, CreateTask,2,(IN_PTR(taskMain ,pd),IN(AMS_UCHAR, priority)))
BMOCK_VOID_METHOD(AmsQueue, PostPayload,2,(RAW_MEM(IN,unsigned char *,buf, len), IN(unsigned short, len) ))




void AMS_Memcpy(void *target,void *source,int length) {
	memcpy(target,source,length);
}

void AMS_Memset(void *target, char c, int length)
{
	memset(target, c, length);
}


AmsQueue* AmsQueue::GetInstance()
{
	static AmsQueue queue;

	return &queue;
}

Config* Config::GetInstance()
{
	static Config cfg;

	return &cfg;
}

Scheduler* Scheduler::GetInstance()
{
	static Scheduler sched;

	return &sched;
}

SsfMngr* SsfMngr::GetInstance()
{
	static SsfMngr ssf;

	return &ssf;
}