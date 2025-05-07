#include "config.h"
#include "liveState.h"
#include "amsDebug.h"

AMS_DEBUG_DEFINE_FILE_INFO("liveState.cpp");
// This function is from ams.cpp - it inserts events to the
// queue.
LiveStateBase* LiveStateBase::ProgramOpen (const char*, Compactor*) {return this;}
LiveStateBase* LiveStateBase::VideoStatus (const char*, Compactor*) {return this;}
LiveStateBase* LiveStateBase::TimerTick   (const char*, Compactor*) {return this;}

/****************************************************
*
****************************************************/
LiveStateBase* LiveStateBase::Application (const char* des, Compactor* comp)
{
	AMS_DEBUG_DEFINE_FUNC_INFO("LiveStateBase::Application");

	PrintName("Application");
	comp->Store(des);
	return this;
}

/****************************************************
*
****************************************************/
InitState* InitState::GetInstance()
{
	AMS_DEBUG_DEFINE_FUNC_INFO("InitState::GetInstance");

	static InitState state;
	return &state;
}

/****************************************************
*
****************************************************/
LiveOffState* LiveOffState::GetInstance()
{
	AMS_DEBUG_DEFINE_FUNC_INFO("LiveOffState::GetInstance");

	static LiveOffState state;
	return &state;
}

/****************************************************
*
****************************************************/
SuspectedSurfState* SuspectedSurfState::GetInstance()
{
	AMS_DEBUG_DEFINE_FUNC_INFO("SuspectedSurfState::GetInstance");

	static SuspectedSurfState state;
	return &state;
}

/****************************************************
*
****************************************************/
LiveState* LiveState::GetInstance()
{
	AMS_DEBUG_DEFINE_FUNC_INFO("LiveState::GetInstance");

	static LiveState state;
	return &state;
}

/****************************************************
*
****************************************************/
SurfState* SurfState::GetInstance()
{
	AMS_DEBUG_DEFINE_FUNC_INFO("SurfState::GetInstance");

	static SurfState state;
	return &state;
}

/****************************************************
*
****************************************************/
StandbyState* StandbyState::GetInstance()
{
	AMS_DEBUG_DEFINE_FUNC_INFO("StandbyState::GetInstance");

	static StandbyState state;
	return &state;
}

/****************************************************
*
****************************************************/
IdleState* IdleState::GetInstance()
{
	AMS_DEBUG_DEFINE_FUNC_INFO("IdleState::GetInstance");

	static IdleState state;
	return &state;
}

/****************************************************
*
****************************************************/
InitState::InitState()
{
	AMS_DEBUG_DEFINE_FUNC_INFO("InitState::InitState");

	name_ = (char*)"InitState";
}

/****************************************************
*
****************************************************/
LiveStateBase* LiveStateBase::LiveOff(const char  *des, Compactor *comp)
{
	AMS_DEBUG_DEFINE_FUNC_INFO("LiveStateBase::LiveOff");

	PrintName("LiveOff");
	Scheduler::GetInstance()->StopTimer(LIVE_TIMERTICK ,0);
	comp->Store(des);
	return LiveOffState::GetInstance();
}

/****************************************************
*
****************************************************/
LiveStateBase* LiveStateBase::ProgramOff(const char *des, Compactor *comp)
{
	AMS_DEBUG_DEFINE_FUNC_INFO("LiveStateBase::ProgramOff");

	PrintName("ProgramOff");
	Scheduler::GetInstance()->StopTimer(LIVE_TIMERTICK ,0);
	comp->Send(des); //Send to compactor in order to write prg. off (TDMB)
	return this;
}

/****************************************************
*
****************************************************/
LiveStateBase* LiveStateBase::Standby(const char  *des, Compactor *comp)
{
	AMS_DEBUG_DEFINE_FUNC_INFO("LiveStateBase::Standby");

	PrintName("Standby");
	if (des[0] == STANDBY_OUT) 
		return this;
	Scheduler::GetInstance()->StopTimer(LIVE_TIMERTICK,0);
	comp->SetTimeStamp();
	comp->Send(des);
	return StandbyState::GetInstance();
}

/****************************************************
*
****************************************************/
LiveStateBase* LiveStateBase::StreamOpen(const char  *des, Compactor *comp)
{
	AMS_DEBUG_DEFINE_FUNC_INFO("LiveStateBase::StreamOpen");

	PrintName("StreamOpen");
	comp->Store(des);
	return this;
}

/****************************************************
*
****************************************************/
LiveStateBase* LiveStateBase::StreamClose(const char  *des, Compactor *comp)
{
	AMS_DEBUG_DEFINE_FUNC_INFO("LiveStateBase::StreamClose");

	PrintName("StreamClose");
	comp->Store(des);
	return this;
}

/****************************************************
*
****************************************************/
LiveStateBase* InitState::Standby(const char* des, Compactor* comp)
{
	AMS_DEBUG_DEFINE_FUNC_INFO("InitState::Standby");

	PrintName("Standby");

	if( false == mCfgInstance->IsDtuneIncluded() )
		return this;

	comp->SetTimeStamp();
	comp->Send( des );
	if( des[0] == STANDBY_OUT )
	{
		PrintName("goto LiveState");
		return LiveState::GetInstance();
	}
	PrintName("goto StandbyState");
	return StandbyState::GetInstance();
}

/****************************************************
*
****************************************************/
LiveStateBase* InitState::ProgramOpen(const char  *des, Compactor *comp)
{
	AMS_DEBUG_DEFINE_FUNC_INFO("InitState::ProgramOpen");

    PrintName("ProgramOpen");
	comp->SetTimeStamp();
	Scheduler::GetInstance()->StartTimer(mCfgInstance->GetMinDuration(), LIVE_TIMERTICK ,0);
	comp->Store(des);

	return SuspectedSurfState::GetInstance();
}

/****************************************************
* TODO get rid of this function.
****************************************************/
LiveStateBase* InitState::Application(const char  *des, Compactor *comp)
{
	AMS_DEBUG_DEFINE_FUNC_INFO("InitState::Application");

	PrintName("Application");
	comp->Store(des);
	return this;
}

/****************************************************
*
****************************************************/
LiveStateBase* IdleState::ProgramOpen(const char  *des, Compactor *comp)
{
	AMS_DEBUG_DEFINE_FUNC_INFO("IdleState::ProgramOpen");

	PrintName("ProgramOpen");
	comp->SetTimeStamp();
	Scheduler::GetInstance()->StartTimer(mCfgInstance->GetMinDuration(), LIVE_TIMERTICK ,0);
	comp->Store(des);
	return SuspectedSurfState::GetInstance();
}

/****************************************************
*
****************************************************/
LiveStateBase* LiveState::ProgramOpen(const char  *des, Compactor *comp)
{
	AMS_DEBUG_DEFINE_FUNC_INFO("LiveState::ProgramOpen");

	PrintName("ProgramOpen");
	comp->SetTimeStamp();
	Scheduler::GetInstance()->StartTimer(mCfgInstance->GetMinDuration(), LIVE_TIMERTICK ,0);
	comp->Store(des);
	return SuspectedSurfState::GetInstance();
}

/****************************************************
*
****************************************************/
LiveStateBase* LiveState::StreamOpen(const char  *des, Compactor *comp)
{
	AMS_DEBUG_DEFINE_FUNC_INFO("LiveState::StreamOpen");

	PrintName("StreamOpen");
	comp->SetTimeStamp();
	Scheduler::GetInstance()->StartTimer(mCfgInstance->GetMinDuration(), LIVE_TIMERTICK ,0);
	comp->Store(des);
	return this;
}

/****************************************************
*
****************************************************/
LiveStateBase* LiveState::StreamClose(const char  *des, Compactor *comp)
{
	AMS_DEBUG_DEFINE_FUNC_INFO("LiveState::StreamClose");

	PrintName("StreamClose");
	comp->Store(des);
	return this;
}

/****************************************************
*
****************************************************/
LiveStateBase* LiveState::VideoStatus(const char  *des, Compactor *comp)
{
	AMS_DEBUG_DEFINE_FUNC_INFO("LiveState::VideoStatus");

	PrintName("VideoStatus");
	comp->SetTimeStamp();
	comp->Send(des);
	return this;
}

/****************************************************
*
****************************************************/
LiveStateBase* LiveState::Application(const char  *des, Compactor *comp)
{
	AMS_DEBUG_DEFINE_FUNC_INFO("LiveState::Application");

	PrintName("Application");
	comp->SetTimeStamp();
	comp->Send(des);
	return this;
}

/****************************************************
*
****************************************************/
LiveStateBase* LiveState::TimerTick(const char  *des, Compactor *comp)
{
	AMS_DEBUG_DEFINE_FUNC_INFO("LiveState::TimerTick");

	PrintName("Timer");
	comp->Send(des);
	return this;
}

/****************************************************
*
****************************************************/
LiveStateBase* SurfState::ProgramOpen(const char  *des, Compactor *comp)
{
	AMS_DEBUG_DEFINE_FUNC_INFO("SurfState::ProgramOpen");

	PrintName("ProgramOpen");
	Scheduler::GetInstance()->StartTimer(mCfgInstance->GetMinDuration(), LIVE_TIMERTICK ,0);
	comp->SetTimeStamp();
	comp->Store(des);
	return this;
}

/****************************************************
*
****************************************************/
LiveStateBase* SurfState::VideoStatus(const char  *des, Compactor *comp)
{
	AMS_DEBUG_DEFINE_FUNC_INFO("SurfState::VideoStatus");

	PrintName("VideoStatus");
	comp->SetTimeStamp();
	comp->Send(des);
	return this;
}

/****************************************************
*
****************************************************/
LiveStateBase* SurfState::Application(const char  *des, Compactor *comp)
{
	AMS_DEBUG_DEFINE_FUNC_INFO("SurfState::Application");

	PrintName("Application");
	comp->SetTimeStamp();
	comp->Send(des);

	return LiveState::GetInstance();
}

/****************************************************
*
****************************************************/
LiveStateBase* SurfState::TimerTick(const char  *des, Compactor *comp)
{
	AMS_DEBUG_DEFINE_FUNC_INFO("SurfState::TimerTick");

	PrintName("Timer");
	comp->Send(des);
    return LiveState::GetInstance();
}

/****************************************************
*
****************************************************/
LiveStateBase* SurfState::Standby(const char  *des, Compactor *comp)
{
	AMS_DEBUG_DEFINE_FUNC_INFO("SurfState::Standby");

	char newdes[] = {LIVE_TIMERTICK,0};
	char newdesStd[] = {STANDBY_IN,0};
	if (des[0] == STANDBY_OUT) 
		return this;

	PrintName("Standby");
	Scheduler::GetInstance()->StopTimer(LIVE_TIMERTICK ,0);
	//Send Live timer tick to compactor
	comp->Send(newdes);
	comp->SetTimeStamp();
	//Send Standby In to compactor
	comp->Send(newdesStd);
	return StandbyState::GetInstance();
}

/****************************************************
*
****************************************************/
LiveStateBase* SuspectedSurfState::ProgramOpen(const char  *des, Compactor *comp)
{
	AMS_DEBUG_DEFINE_FUNC_INFO("LiveStateBase::ProgramOpen");

	char newDes[] = {SURFING,0};
	PrintName("ProgramOpen");
	//Start surf timer
	Scheduler::GetInstance()->StartTimer(mCfgInstance->GetMinDuration(), LIVE_TIMERTICK ,0);
	//Store program open details
	comp->Store(des);
	//Send Surf event to compactor
	comp->Send(newDes);
	comp->SetTimeStamp();
	return SurfState::GetInstance();
}

/****************************************************
*
****************************************************/
LiveStateBase* SuspectedSurfState::ProgramOff(const char  *des, Compactor *comp)
{
	AMS_DEBUG_DEFINE_FUNC_INFO("SuspectedSurfState::ProgramOff");

	char newdes[] = {SURFING,0};
	PrintName("ProgramOff");
	Scheduler::GetInstance()->StopTimer(LIVE_TIMERTICK ,0);
	//Send Surfing event
	comp->Send(newdes);
	comp->SetTimeStamp();
	//Send to compactor in order to write program off (TDMB)
	comp->Send(des); 
	return SurfState::GetInstance();
}

/****************************************************
*
****************************************************/
LiveStateBase* SuspectedSurfState::VideoStatus(const char  *des, Compactor *comp)
{
	AMS_DEBUG_DEFINE_FUNC_INFO("SuspectedSurfState::VideoStatus");

	PrintName("VideoStatus");
	comp->SetTimeStamp();
	comp->Send(des);
	return this;
}

/****************************************************
*
****************************************************/
LiveStateBase* SuspectedSurfState::Application(const char  *des, Compactor *comp)
{
	AMS_DEBUG_DEFINE_FUNC_INFO("SuspectedSurfState::Application");

	PrintName("Application");
	comp->SetTimeStamp();
    comp->Send(des);
	return LiveState::GetInstance();
}

/****************************************************
*
****************************************************/
LiveStateBase* SuspectedSurfState::TimerTick(const char  *des, Compactor *comp)
{
	AMS_DEBUG_DEFINE_FUNC_INFO("SuspectedSurfState::TimerTick");

	PrintName("Timer");
	comp->Send(des);
	return LiveState::GetInstance();
}

/****************************************************
*
****************************************************/
LiveStateBase* SuspectedSurfState::Standby(const char  *des, Compactor *comp)
{
	AMS_DEBUG_DEFINE_FUNC_INFO("SuspectedSurfState::Standby");

	char newdes[] = {LIVE_TIMERTICK,0};
	char newdesstd[] = {STANDBY_IN,0};
	if (des[0] == STANDBY_OUT) 
		return this;

	PrintName("Standby");
	Scheduler::GetInstance()->StopTimer(LIVE_TIMERTICK ,0);
	//Send Live timer tick to compactor
	comp->Send(newdes);
	comp->SetTimeStamp();
	//Send standby IN to compactor
	comp->Send(newdesstd);
	return StandbyState::GetInstance();
}

/****************************************************
*
****************************************************/
LiveStateBase* StandbyState::ProgramOpen(const char  *des, Compactor *comp)
{
	AMS_DEBUG_DEFINE_FUNC_INFO("StandbyState::ProgramOpen");

	PrintName("ProgramOpen");
 	comp->SetTimeStamp();
	comp->Store(des); 
	return this;
}

/****************************************************
*
****************************************************/
LiveStateBase* StandbyState::Standby(const char  *des, Compactor *comp)
{
	AMS_DEBUG_DEFINE_FUNC_INFO("StandbyState::Standby");

	if (des[0] == STANDBY_IN) 
		return this;

	PrintName("Standby");
	comp->SetTimeStamp();
	comp->Send(des);
	return LiveState::GetInstance();
}

/****************************************************
*
****************************************************/
LiveStateBase* StandbyState::Application(const char  *des, Compactor *comp)
{
	AMS_DEBUG_DEFINE_FUNC_INFO("StandbyState::Application");

	PrintName("Application");
	comp->SetTimeStamp();
	comp->Store(des);
	return this;
}

/****************************************************
*
****************************************************/
LiveStateBase* LiveOffState::ProgramOpen(const char  *des, Compactor *comp)
{
	AMS_DEBUG_DEFINE_FUNC_INFO("LiveOffState::ProgramOpen");

	PrintName("ProgramOpen");
	comp->SetTimeStamp();
	Scheduler::GetInstance()->StartTimer(mCfgInstance->GetMinDuration(), LIVE_TIMERTICK ,0);
	comp->Store(des);

	return SuspectedSurfState::GetInstance();
}

/****************************************************
*
****************************************************/
LiveStateBase* LiveOffState::Standby(const char  *des, Compactor *comp)
{
	AMS_DEBUG_DEFINE_FUNC_INFO("LiveOffState::Standby");

	PrintName("Standby");

	if (des[0] == STANDBY_OUT) 
		return this;

	comp->SetTimeStamp();
	comp->Send(des);
	return StandbyState::GetInstance();
}

