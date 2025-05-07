#ifndef PLAY_STATE_H
#define PLAY_STATE_H

#include <framework/inc/compactor.h>
#include <framework/inc/stateBase.h>
#include "amsDebug.h"


#define PLAY_STATE_TIMER 1001

class PlayStateBase: public StateBase
{
public:

	PlayStateBase(){}
	
	virtual PlayStateBase*  PlayOpen (const char* desc , Compactor *comp);
	virtual PlayStateBase*  PlayStart (const char* desc , Compactor *comp);
	virtual PlayStateBase*  TimerTick (const char* desc , Compactor *comp);
	virtual PlayStateBase*  SuspetecTimerTick (const char* desc , Compactor *comp);
	virtual PlayStateBase*  PlayOffset(const char* desc , Compactor *comp);          
	virtual PlayStateBase*  PlaySpeed (const char* desc , Compactor *comp);
	virtual PlayStateBase*  PlayEof   (const char* desc , Compactor *comp);
	virtual PlayStateBase*  PlayOff   (const char* desc , Compactor *comp);
	virtual PlayStateBase*  PlayStop (const char* desc , Compactor *comp);
	virtual PlayStateBase*  PlayOpenMinDuration(const char* desc, Compactor *comp);
	virtual PlayStateBase*  PlayOpenImmediate(const char* desc, Compactor *comp);
	

protected:
	void PlayEOF_DumpAndSend(const char* desc, Compactor *comp);/*used in suspectedPlayState & SpeedWaitingSytate in order to dump the last playback event before timer tick and write playback EOF*/
};


/********************************************************
*
********************************************************/
class InitPlayState : public PlayStateBase
{
public:
	static InitPlayState* GetInstance();

private:
	InitPlayState();
};

/********************************************************
*
********************************************************/
class PlaybackState : public PlayStateBase
{
public:
	static PlaybackState* GetInstance();
	virtual PlayStateBase* PlayOffset(const char* desc , Compactor *comp);
	virtual PlayStateBase* PlayStop(const char* desc , Compactor *comp);
	virtual PlayStateBase* PlaySpeed (const char* desc , Compactor *comp);
	virtual PlayStateBase*  SuspetecTimerTick(const char* desc, Compactor *comp);
// must be added for Foxtel
//	virtual PlayStateBase* PlayStart(const char* desc , Compactor *comp);


private:
	PlaybackState() {name_ = (char*)"PlaybackState";}
};

/********************************************************
*
********************************************************/
class SpeedWaitingState : public PlayStateBase
{
public:
	static SpeedWaitingState* GetInstance();
	virtual PlayStateBase* TimerTick (const char* desc , Compactor *comp);
	virtual PlayStateBase* PlayOffset(const char* desc , Compactor *comp);
	virtual PlayStateBase* PlaySpeed (const char* desc , Compactor *comp);
	virtual PlayStateBase* PlayOpenImmediate(const char* desc, Compactor *comp);
	virtual PlayStateBase* PlayEof(const char* desc , Compactor *comp);
	virtual PlayStateBase* PlayStop(const char* desc , Compactor *comp);

private:
	SpeedWaitingState() {name_ = (char*)"SpeedWaitingState" ;}
};

/********************************************************
*
********************************************************/
class OffsetState : public PlayStateBase
{
public:
	static OffsetState* GetInstance();
	virtual PlayStateBase* PlaySpeed(const char* desc , Compactor *comp);
	virtual PlayStateBase* PlayStop (const char* desc , Compactor *comp);
	
private:
	OffsetState() {name_ = (char*)"OffsetState" ;}
};

/********************************************************
*
********************************************************/
class SuspectedPlayState :public PlayStateBase
{
public:
	static SuspectedPlayState* GetInstance();
	virtual PlayStateBase* TimerTick (const char* desc , Compactor *comp);
	virtual PlayStateBase*  SuspetecTimerTick (const char* desc , Compactor *comp);
	virtual PlayStateBase* PlayOffset(const char* desc , Compactor *comp);
	virtual PlayStateBase* PlaySpeed (const char* desc , Compactor *comp);
	virtual PlayStateBase* PlayOpenImmediate(const char* desc, Compactor *comp);
	virtual PlayStateBase* PlayEof(const char* desc , Compactor *comp);
private:
	SuspectedPlayState() {name_ = (char*)"SuspactedPlay";}
	
};

#endif


