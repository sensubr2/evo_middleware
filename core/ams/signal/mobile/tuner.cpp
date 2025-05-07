#include <amsportinglayer/inc/Timer.h>
#include <signal/mobile/inc/tuner.h>
#include <framework/inc/outBuffer.h>
#include <framework/inc/utils.h>
#include <framework/inc/scheduler.h>
#include "amsDebug.h"


#define mCfgInstance Config::GetInstance()

/******************************************************
*
******************************************************/
void Tuner::SignalLoss(const char* desc , Compactor *comp)
{
	Scheduler::GetInstance()->StartTimer(mCfgInstance->GetSignalLossMinDuration(), SIGNAL_TIMERTICK , SIGNAL_TIMERTICK );
	comp->Store(desc);

}

/******************************************************
*
******************************************************/
void Tuner::SignalLock(const char* desc , Compactor *)
{
	Scheduler::GetInstance()->StopTimer(SIGNAL_TIMERTICK, SIGNAL_TIMERTICK );
}

/******************************************************
*
******************************************************/
void Tuner::TimerTick(const char* desc , Compactor *comp)
{
	comp->SetTimeStamp((AmsTimer::GetCurrTime()) - (mCfgInstance->GetSignalLossMinDuration()));
	comp->Send(desc);
}
