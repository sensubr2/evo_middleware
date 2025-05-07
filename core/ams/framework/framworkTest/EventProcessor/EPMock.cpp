#include <stdafx.h>
#define __wtypes_h__
#include <framework/inc/Scheduler.h>
#include <framework/inc/StateBase.h>
#include <framework/inc/Compactor.h>
#include <framework/inc/notifier.h>
#include <framework/inc/observer.h>
#include <live/inc/LiveCompactor.h>
#include <amsportinglayer/inc/Timer.h>
#include <config/inc/Config.h>
#include <ssfmngr/inc/PersistData.h>

namespace std {
	ostream &operator << (ostream &os,const OutBufferBe &) {
		return os;
	}
	istream &operator >> (istream &is,OutBufferBe &) {
		return is;
	}
}


BMOCK_VOID_METHOD(Scheduler,StartTimer,3,(IN(int,duration),IN(AmsEvent,evt),IN(unsigned long,tag)))
BMOCK_VOID_METHOD(Scheduler,StopTimer,2,(IN(AmsEvent,evt),IN(unsigned long,tag)))
BMOCK_CONSTRUCTOR(Compactor,1,(IN_PTR(EventProcessor *,ep)))
BMOCK_VOID_METHOD(Compactor,SetTimeStamp,0,())
BMOCK_VOID_METHOD(Compactor,ResetData,0,())

BMOCK_VOID_METHOD(Compactor,Send,1,(IN(char const *,event)))
BMOCK_VOID_METHOD(LiveCompactor,Store,1,(RAW_MEM(IN,char const *,buf,1)))
BMOCK_VOID_METHOD(LiveCompactor,WriteData,1,(IN(OutBufferBe &,buf)))
BMOCK_VOID_METHOD(LiveCompactor,ResetData,0,())

BMOCK_VOID_METHOD(StateBase,PrintName,1,(IN(const char *,name)))
BMOCK_METHOD(long,AmsTimer,GetCurrTime,0,())


BMOCK_VOID_METHOD(SsfMngr,SystemInit,0,())
BMOCK_VOID_METHOD(SsfMngr,ImmediateCallback,0,())
BMOCK_VOID_METHOD(SsfMngr,CallbackTimerArrived,1,(RAW_MEM(IN,char const *,buf,1)))
BMOCK_METHOD(int,SsfMngr,UpdateConnectionWin,0,())
BMOCK_METHOD(int,SsfMngr,Open,0,())
BMOCK_METHOD(unsigned long,SsfMngr,GetConnectionWin,0,())
BMOCK_VOID_METHOD(SsfMngr,Close,2,(IN(bool,openNew),IN(unsigned short,mode)))
BMOCK_VOID_METHOD(SsfMngr,InitFiles,0,())

long Compactor::lastDateTimeRec_ = 0;
void Notifier::AddObserver(Observer *obsrv){}
Config::Config(){}
Scheduler::Scheduler(){}
SsfMngr::SsfMngr(){}
PersistData::PersistData(){}

Config* Config::GetInstance()
{
	static Config cfg;
	return &cfg;
}

Scheduler* Scheduler::GetInstance()
{
	static Scheduler schd;
	return &schd;
}

SsfMngr* SsfMngr::GetInstance()
{
	static SsfMngr ssf;
	return &ssf;
}

void AMS_Memcpy(void *target,void *source,int length) {
	memcpy(target,source,length);
}

void AMS_Memset(void *target, char c, int length)
{
	memset(target, c, length);
}