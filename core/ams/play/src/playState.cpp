#include <play/inc/playState.h>
#include <config/inc/config.h>
#include <framework/inc/scheduler.h>
#include "amsDebug.h"

AMS_DEBUG_DEFINE_FILE_INFO("playState.cpp");

PlayStateBase* PlayStateBase::TimerTick (const char* , Compactor*)
{
	AMS_DEBUG_DEFINE_FUNC_INFO("PlayStateBase::TimerTick");

	PrintName("TimerTick");
	return this;
}

PlayStateBase* PlayStateBase::PlayOffset(const char* , Compactor*)
{
	AMS_DEBUG_DEFINE_FUNC_INFO("PlayStateBase::PlayOffset");

	PrintName("PlayOffset");
	return this;
}

PlayStateBase* PlayStateBase::PlaySpeed (const char* , Compactor*)
{
	AMS_DEBUG_DEFINE_FUNC_INFO("PlayStateBase::PlaySpeed");

	PrintName("PlaySpeed");
	return this;
}

PlayStateBase* PlayStateBase::PlayStop (const char* , Compactor*)
{
	AMS_DEBUG_DEFINE_FUNC_INFO("PlayStateBase::PlayStop");

	PrintName("PlayStop");
	return this;
}

// Remove the foxtel fix below
//PlayStateBase* PlayStateBase::PlayStart (const char* , Compactor*) {return this;}
/****************************************************
*
****************************************************/
InitPlayState* InitPlayState::GetInstance()
{
	AMS_DEBUG_DEFINE_FUNC_INFO("InitPlayState::GetInstance");

	static InitPlayState state;
	return &state;
}

/****************************************************
*
****************************************************/
PlaybackState* PlaybackState::GetInstance()
{
	AMS_DEBUG_DEFINE_FUNC_INFO("PlaybackState::GetInstance");

	static PlaybackState state;
	return &state;
}

/****************************************************
*
****************************************************/
SuspectedPlayState* SuspectedPlayState::GetInstance()
{
	AMS_DEBUG_DEFINE_FUNC_INFO("SuspectedPlayState::GetInstance");

	static SuspectedPlayState state;
	return &state;
}

/****************************************************
*
****************************************************/
OffsetState* OffsetState::GetInstance()
{
	AMS_DEBUG_DEFINE_FUNC_INFO("OffsetState::GetInstance");

	static OffsetState state;
	return &state;
}

/****************************************************
*
****************************************************/
SpeedWaitingState* SpeedWaitingState::GetInstance()
{
	AMS_DEBUG_DEFINE_FUNC_INFO("SpeedWaitingState::GetInstance");

	static SpeedWaitingState state;
	return &state;
}

/****************************************************
*
****************************************************/
InitPlayState::InitPlayState()
{
	AMS_DEBUG_DEFINE_FUNC_INFO("InitPlayState::InitPlayState");

	name_ = (char*)"InitPlayState";
}

/****************************************************
*
****************************************************/
PlayStateBase* PlayStateBase::PlayOpen(const char* , Compactor *comp)
{
	AMS_DEBUG_DEFINE_FUNC_INFO("PlayStateBase::PlayOpen");

	PrintName("PlayOpen");
	Scheduler::GetInstance()->StartTimer(mCfgInstance->GetPlayMinDuration(), PLAY_TIMERTICK ,0);
	comp->SetTimeStamp();

	return SuspectedPlayState::GetInstance(); ;
}

/****************************************************
*
****************************************************/
PlayStateBase* PlayStateBase::PlayOpenMinDuration(const char* , Compactor *comp)
{
	AMS_DEBUG_DEFINE_FUNC_INFO("PlayStateBase::PlayOpenMinDuration");

	PrintName("PlayOpenMinDuration");
	Scheduler::GetInstance()->StartTimer(mCfgInstance->GetPlayMinDuration(), PLAY_TIMERTICK ,0);
	comp->SetTimeStamp();
	return SuspectedPlayState::GetInstance();
}

/************************************************************************/
/*                                                                      */
/************************************************************************/
PlayStateBase* PlayStateBase::PlayOpenImmediate(const char* , Compactor *)
{
	AMS_DEBUG_DEFINE_FUNC_INFO("PlayStateBase::PlayOpenImmediate");

	PrintName("PlayOpenImmediate");
	return OffsetState::GetInstance();
}

// this has to be removed to work on Foxtel
/****************************************************
*
****************************************************/
PlayStateBase* PlayStateBase::PlayStart(const char* desc , Compactor *comp)
{
	AMS_DEBUG_DEFINE_FUNC_INFO("PlayStateBase::PlayStart");

	PrintName("PlayStart");
	if (mCfgInstance->GetPlayMinDuration() == 0)
	{
       return OffsetState::GetInstance();
	}

	Scheduler::GetInstance()->StartTimer(mCfgInstance->GetPlayMinDuration(), PLAY_TIMERTICK ,0);
	Scheduler::GetInstance()->StartTimer(mCfgInstance->GetSpeedMinDuration(), PLAY_SUSPECTED_TIMERTICK ,0);
	comp->SetTimeStamp();
	comp->Store(desc);

	return SuspectedPlayState::GetInstance();
}

/****************************************************
*
****************************************************/
PlayStateBase* PlayStateBase::PlayEof(const char* desc , Compactor *comp)
{
	AMS_DEBUG_DEFINE_FUNC_INFO("PlayStateBase::PlayEof");

	PrintName("PlayEof");
	comp->SetTimeStamp();
	comp->Send(desc);
	return this;
}

/****************************************************
*
****************************************************/
PlayStateBase* PlayStateBase::PlayOff(const char* desc , Compactor *comp)
{
	AMS_DEBUG_DEFINE_FUNC_INFO("PlayStateBase::PlayOff");

	PrintName("PlayOff");
	comp->Store(desc);
	Scheduler::GetInstance()->StopTimer(PLAY_TIMERTICK,0);
	Scheduler::GetInstance()->StopTimer(PLAY_SUSPECTED_TIMERTICK,0);
	return InitPlayState::GetInstance();
}

/****************************************************
*
****************************************************/
PlayStateBase* PlayStateBase::SuspetecTimerTick(const char* desc , Compactor *comp)
{
	AMS_DEBUG_DEFINE_FUNC_INFO("PlayStateBase::SuspetecTimerTick");

	PrintName("SuspetecTimerTick");
	return this;
}

/************************************************************************/
/*                                                                      */
/************************************************************************/
PlayStateBase* SuspectedPlayState::PlayOpenImmediate(const char* , Compactor *)
{
	AMS_DEBUG_DEFINE_FUNC_INFO("SuspectedPlayState::PlayOpenImmediate");

	PrintName("PlayOpenImmediate: FATAL_ERROR this Event shouldn't appear in this platform");
	Scheduler::GetInstance()->StopTimer(PLAY_TIMERTICK,0);
	return InitPlayState::GetInstance();
}

/****************************************************
*
****************************************************/
PlayStateBase* SuspectedPlayState::TimerTick(const char* desc , Compactor *comp)
{
	AMS_DEBUG_DEFINE_FUNC_INFO("SuspectedPlayState::TimerTick");

	PrintName("TimerTick");
	comp->Send(desc);
	return PlaybackState::GetInstance();
}

/****************************************************
*
****************************************************/
PlayStateBase* SuspectedPlayState::PlayEof(const char* desc , Compactor *comp)
{
	AMS_DEBUG_DEFINE_FUNC_INFO("SuspectedPlayState::PlayEof");

	PrintName("PlayEof");
	char descriptor[]= {PLAY_TIMERTICK};

	Scheduler::GetInstance()->StopTimer(PLAY_TIMERTICK,0);
	Scheduler::GetInstance()->StopTimer(PLAY_SUSPECTED_TIMERTICK,0);
	comp->Send(descriptor);
	comp->SetTimeStamp();
	comp->Send(desc);
	return PlaybackState::GetInstance();
}

/****************************************************
*
****************************************************/
PlayStateBase* SuspectedPlayState::PlayOffset(const char* , Compactor* )
{
	AMS_DEBUG_DEFINE_FUNC_INFO("SuspectedPlayState::PlayOffset");

	PrintName("PlayOffset");
	return this;
}

/****************************************************
*
****************************************************/
PlayStateBase* SuspectedPlayState::PlaySpeed(const char* desc , Compactor* comp)
{
	AMS_DEBUG_DEFINE_FUNC_INFO("SuspectedPlayState::PlaySpeed");
	
	PrintName("PlaySpeed");
	comp->SetTimeStamp();
	comp->Store(desc);
	Scheduler::GetInstance()->StartTimer(mCfgInstance->GetSpeedMinDuration(), PLAY_SUSPECTED_TIMERTICK ,0);
	return this;
}

/****************************************************
*
****************************************************/
PlayStateBase* SuspectedPlayState::SuspetecTimerTick(const char* desc , Compactor *comp)
{
	AMS_DEBUG_DEFINE_FUNC_INFO("SuspectedPlayState::SuspetecTimerTick");

	PrintName("SuspetecTimerTick");
	comp->Store(desc);
	return this;
}


/****************************************************
*
****************************************************/
PlayStateBase* PlaybackState::PlayOffset(const char* desc, Compactor *comp)
{
	AMS_DEBUG_DEFINE_FUNC_INFO("PlaybackState::PlayOffset");

	PrintName("PlayOffset");
	comp->SetTimeStamp();
	comp->Store(desc);
	comp->Send(desc);
	return OffsetState::GetInstance();
}

/****************************************************
*
****************************************************/
PlayStateBase* PlaybackState::PlayStop(const char* desc, Compactor *comp)
{
	AMS_DEBUG_DEFINE_FUNC_INFO("PlaybackState::PlayStop");

	PrintName("PlayStop");
	Scheduler::GetInstance()->StopTimer(PLAY_TIMERTICK,0);
	Scheduler::GetInstance()->StopTimer(PLAY_SUSPECTED_TIMERTICK,0);
	comp->SetTimeStamp();
	comp->Store(desc);
	comp->Send(desc);
	return InitPlayState::GetInstance();
}

/****************************************************
*
****************************************************/
PlayStateBase* PlaybackState::PlaySpeed(const char* desc , Compactor *comp)
{
	AMS_DEBUG_DEFINE_FUNC_INFO("PlaybackState::PlaySpeed");

	PrintName("PlaySpeed");
	Scheduler::GetInstance()->StartTimer(mCfgInstance->GetSpeedMinDuration(), PLAY_TIMERTICK ,0);
	comp->SetTimeStamp();
	comp->Store(desc);
	return SpeedWaitingState::GetInstance();
}

/****************************************************
*
****************************************************/
PlayStateBase* PlaybackState::SuspetecTimerTick(const char* desc, Compactor *comp)
{
	AMS_DEBUG_DEFINE_FUNC_INFO("PlaybackState::SuspetecTimerTick");

	PrintName("SuspetecTimerTick");
	char descriptor[]= {PLAY_TIMERTICK};
	comp->Send(descriptor);
	return this;
}

/****************************************************
*
****************************************************/
PlayStateBase* OffsetState::PlayStop(const char* desc , Compactor *comp)
{
	AMS_DEBUG_DEFINE_FUNC_INFO("OffsetState::PlayStop");

	PrintName("PlayStop");
	comp->Send(desc);
	return this;
}

// this has to be added to work on Foxtel
/****************************************************
*
****************************************************/
//PlayStateBase* PlaybackState::PlayStart(const char* desc , Compactor *comp)
//{
//	PrintName("PlayStart");
//	comp->SetTimeStamp();
//	comp->Send(desc);
//
//	return PlaybackState::GetInstance();
//}

/******************************************************
*
******************************************************/
PlayStateBase* SpeedWaitingState::PlayOpenImmediate(const char* , Compactor *)
{
	AMS_DEBUG_DEFINE_FUNC_INFO("SpeedWaitingState::PlayOpenImmediate");

	PrintName("PlayOpenImmediate");
	Scheduler::GetInstance()->StopTimer(PLAY_TIMERTICK,0);
	return OffsetState::GetInstance();
}

/****************************************************
*
****************************************************/
PlayStateBase* SpeedWaitingState::PlayOffset(const char* , Compactor *comp)
{
	AMS_DEBUG_DEFINE_FUNC_INFO("SpeedWaitingState::PlayOffset");

	PrintName("PlayOffset");
	comp->SetTimeStamp();
	Scheduler::GetInstance()->StopTimer(PLAY_TIMERTICK,0);
	return OffsetState::GetInstance();
}

/****************************************************
*
****************************************************/
PlayStateBase* SpeedWaitingState::PlaySpeed(const char* desc , Compactor *comp)
{
	AMS_DEBUG_DEFINE_FUNC_INFO("SpeedWaitingState::PlaySpeed");

	PrintName("PlaySpeed");
	comp->SetTimeStamp();
	Scheduler::GetInstance()->StartTimer(mCfgInstance->GetSpeedMinDuration(), PLAY_TIMERTICK ,0);
	comp->Store(desc);
	return this;
}

/****************************************************
*
****************************************************/
PlayStateBase* SpeedWaitingState::PlayEof(const char* desc , Compactor *comp)
{
	AMS_DEBUG_DEFINE_FUNC_INFO("SpeedWaitingState::PlayEof");

	PrintName("PlayEof");
	char descriptor[]= {PLAY_TIMERTICK};

	Scheduler::GetInstance()->StopTimer(PLAY_TIMERTICK,0);
	comp->Send(descriptor);
	comp->SetTimeStamp();
	comp->Send(desc);
	return PlaybackState::GetInstance();
}

/****************************************************
*
****************************************************/
PlayStateBase* SpeedWaitingState::TimerTick(const char* desc, Compactor *comp)
{
	AMS_DEBUG_DEFINE_FUNC_INFO("SpeedWaitingState::TimerTick");

	PrintName("TimerTick");
	comp->Send(desc);
	return PlaybackState::GetInstance();
}

/****************************************************
*
****************************************************/
PlayStateBase* SpeedWaitingState::PlayStop(const char* desc, Compactor *comp)
{
	AMS_DEBUG_DEFINE_FUNC_INFO("SpeedWaitingState::PlayStop");

	PrintName("PlayStop");
	Scheduler::GetInstance()->StopTimer(PLAY_TIMERTICK,0);
	Scheduler::GetInstance()->StopTimer(PLAY_SUSPECTED_TIMERTICK,0);
	comp->SetTimeStamp();
	comp->Store(desc);
	comp->Send(desc);
	return InitPlayState::GetInstance();
}


/****************************************************
*
****************************************************/
PlayStateBase* OffsetState::PlaySpeed(const char* desc , Compactor *comp)
{
	AMS_DEBUG_DEFINE_FUNC_INFO("OffsetState::PlaySpeed");

	PrintName("PlaySpeed");
	comp->SetTimeStamp();
	comp->Send(desc);
	return PlaybackState::GetInstance();
}





