#ifndef __LIVE_STATE_H
#define __LIVE_STATE_H

#include <amsportinglayer/inc/Timer.h>
#include <framework/inc/compactor.h>
#include <framework/inc/stateBase.h>
#include "amsDebug.h"


#define STATE_TIMER 1000

class LiveStateBase: public StateBase
{
public:

	LiveStateBase(){}
	virtual LiveStateBase* ProgramOpen  (const char  *descriptor, Compactor *comp);
	virtual LiveStateBase* ProgramOff   (const char  *descriptor, Compactor *comp);
	virtual LiveStateBase* StreamOpen   (const char  *descriptor, Compactor *comp);
	virtual LiveStateBase* StreamClose  (const char  *descriptor, Compactor *comp);
	virtual LiveStateBase* VideoStatus  (const char  *descriptor, Compactor *comp);
	virtual LiveStateBase* Application  (const char  *descriptor, Compactor *comp);
	virtual LiveStateBase* TimerTick    (const char  *descriptor, Compactor *comp);
	virtual LiveStateBase* Standby      (const char  *descriptor, Compactor *comp);
	virtual LiveStateBase* LiveOff      (const char  *descriptor, Compactor *comp);
};

/********************************************************
*
********************************************************/
class InitState : public LiveStateBase
{
public:
	static InitState* GetInstance();	
	virtual LiveStateBase* ProgramOpen (const char  *descriptor, Compactor *comp);
	virtual LiveStateBase* Application (const char  *descriptor, Compactor *comp);
	virtual LiveStateBase* Standby     (const char  *descriptor, Compactor *comp);

private:
	InitState();	
};

/********************************************************
*
********************************************************/
class LiveState : public LiveStateBase
{
public:
	static LiveState* GetInstance();	
	virtual LiveStateBase* ProgramOpen (const char  *descriptor, Compactor *comp);
	virtual LiveStateBase* StreamOpen  (const char  *descriptor, Compactor *comp);
	virtual LiveStateBase* StreamClose (const char  *descriptor, Compactor *comp);
	virtual LiveStateBase* VideoStatus (const char  *descriptor, Compactor *comp);
	virtual LiveStateBase* Application (const char  *descriptor, Compactor *comp);
	virtual LiveStateBase* TimerTick   (const char  *descriptor, Compactor *comp);

private:
	LiveState(){name_ = (char*)"LiveState";}
};

/********************************************************
*
********************************************************/
class SurfState : public LiveStateBase
{
public:
	static SurfState* GetInstance();
	virtual LiveStateBase* ProgramOpen (const char  *descriptor, Compactor *comp);
	virtual LiveStateBase* VideoStatus (const char  *descriptor, Compactor *comp);
	virtual LiveStateBase* Application (const char  *descriptor, Compactor *comp);
	virtual LiveStateBase* TimerTick   (const char  *descriptor, Compactor *comp);
	virtual LiveStateBase* Standby     (const char  *descriptor, Compactor *comp);

private:
	SurfState(){name_ = (char*)"SurfState";}

};

/********************************************************
*
********************************************************/
class SuspectedSurfState : public LiveStateBase
{
public:
	static SuspectedSurfState* GetInstance();
	virtual LiveStateBase* ProgramOpen (const char  *descriptor, Compactor *comp);
	virtual LiveStateBase* ProgramOff  (const char  *descriptor, Compactor *comp);
	virtual LiveStateBase* VideoStatus (const char  *descriptor, Compactor *comp);
	virtual LiveStateBase* Application (const char  *descriptor, Compactor *comp);
	virtual LiveStateBase* TimerTick   (const char  *descriptor, Compactor *comp);
	virtual LiveStateBase* Standby     (const char  *descriptor, Compactor *comp);

private:
	SuspectedSurfState(){name_ = (char*)"SuspectedSurfState";}

};

/********************************************************
*
********************************************************/
class StandbyState : public LiveStateBase
{
public:
	static StandbyState* GetInstance();
	virtual LiveStateBase* ProgramOpen (const char  *descriptor, Compactor *comp);
	virtual LiveStateBase* Standby     (const char  *descriptor, Compactor *comp);
	virtual LiveStateBase* Application (const char  *descriptor, Compactor *comp);

private:
	StandbyState(){name_ = (char*)"StandbyState";}

};

/********************************************************
*
********************************************************/
class IdleState : public LiveStateBase
{
public:
	static IdleState* GetInstance();
	virtual LiveStateBase* ProgramOpen (const char  *descriptor, Compactor *comp);

private:
	IdleState(){name_ = (char*)"IdleState";}

};

/********************************************************
*
********************************************************/
class LiveOffState  : public LiveStateBase
{
public:
	static LiveOffState* GetInstance();
	virtual LiveStateBase* ProgramOpen (const char  *descriptor, Compactor *comp);
	virtual LiveStateBase* Standby (const char  *descriptor, Compactor *comp);

private:
	LiveOffState(){name_ = (char*)"LiveOffState";}

};

#endif


