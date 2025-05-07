#include <stdafx.h>
#define __wtypes_h__
#include <Framework/EventProcessor.h>
#include <Framework/Scheduler.h>
#include <Framework/StateBase.h>
#include <Framework/Compactor.h>
#include <Framework/notifier.h>
#include <Play/PlayCompactor.h>
#include <AmsPortingLayer/Timer.h>
#include <Config/Config.h>
#include <SsfMngr/PersistData.h>

namespace std {
	ostream &operator << (ostream &os,const OutBufferBe &) {
		return os;
	}
	istream &operator >> (istream &is,OutBufferBe &) {
		return is;
	}
}
BMOCK_CONSTRUCTOR(EventProcessor,0,())
BMOCK_VOID_METHOD(EventProcessor,ProcessEvent,1,(IN(char const *,event)))
BMOCK_VOID_METHOD(Scheduler,StartTimer,3,(IN(int,duration),IN(AmsEvent,evt),IN(unsigned long,tag)))
BMOCK_VOID_METHOD(Scheduler,StopTimer,2,(IN(AmsEvent,evt),IN(unsigned long,tag)))
BMOCK_CONSTRUCTOR(Compactor,1,(IN_PTR(EventProcessor *,ep)))
BMOCK_VOID_METHOD(Compactor,SetTimeStamp,0,())
BMOCK_VOID_METHOD(Compactor,ResetData,0,())

BMOCK_VOID_METHOD(Compactor,Send,1,(IN(char const *,event)))
BMOCK_VOID_METHOD(PlayCompactor,Store,1,(RAW_MEM(IN,char const *,buf,1)))
BMOCK_VOID_METHOD(PlayCompactor,WriteData,1,(IN(OutBufferBe &,buf)))
BMOCK_VOID_METHOD(PlayCompactor,ResetData,0,())

BMOCK_VOID_METHOD(StateBase,PrintName,1,(IN(const char *,name)))
BMOCK_VOID_METHOD(StateBase,PrintName,0,())
BMOCK_METHOD(long,AmsTimer,GetCurrTime,0,())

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
