#include <signal/inc/signalState.h>
#include <framework/inc/utils.h>
#include "amsDebug.h"

AMS_DEBUG_DEFINE_FILE_INFO("signalState.cpp");
/************************************************************************/
/*                                                                      */
/************************************************************************/
#define mCfgInstance Config::GetInstance()
/************************************************************************/
/*                                                                      */
/************************************************************************/
ApgBootendState* ApgBootendState::GetInstance()
{
	AMS_DEBUG_DEFINE_FUNC_INFO("ApgBootendState::GetInstance");

	static ApgBootendState state;
	return &state;
}

/******************************************************
*
******************************************************/
void ApgBootendState::SignalLoss(const char* desc , Compactor *comp)
{
	AMS_DEBUG_DEFINE_FUNC_INFO("ApgBootendState::SignalLoss");

	/* tmp, ICD update... */
	return;
	
	AMS_DEBUG_TRACE(("processing SignalLoss Event\n"));
	unsigned long tunerId = SetLong(desc + TUNER_INFO);
	if (tunerId >= TUNERS_NUM)
		return;

	Scheduler::GetInstance()->StartTimer(mCfgInstance->GetSignalLossMinDuration(), SIGNAL_TIMERTICK , tunerId );
	comp->Store(desc);
}

/******************************************************
*
******************************************************/
void ApgBootendState::SignalLock(const char* desc , Compactor *)
{
	AMS_DEBUG_DEFINE_FUNC_INFO("ApgBootendState::SignalLock");

	/* tmp, ICD update... */
	return;
	
	AMS_DEBUG_TRACE(("processing SignalLock Event\n"));

	unsigned long tunerId = SetLong(desc + TUNER_INFO);

	if (tunerId >= TUNERS_NUM)
		return;

	Scheduler::GetInstance()->StopTimer(SIGNAL_TIMERTICK, tunerId );
}

/******************************************************
*
******************************************************/
void ApgBootendState::TimerTick(const char* desc , Compactor *comp)
{
	AMS_DEBUG_DEFINE_FUNC_INFO("ApgBootendState::TimerTick");

	/* tmp, ICD update... */
	return;
	
	AMS_DEBUG_TRACE(("processing TimerTick Event\n"));
	
	unsigned long tunerId = SetLong(desc + TUNER_INFO);

	if (tunerId >= TUNERS_NUM)
		return;

	comp->SetTimeStamp((AmsTimer::GetCurrTime()) - (mCfgInstance->GetSignalLossMinDuration()));
	comp->Send(desc);
}


/************************************************************************/
/*                                                                      */
/************************************************************************/
ApgBootscanState* ApgBootscanState::GetInstance()
{
	AMS_DEBUG_DEFINE_FUNC_INFO("ApgBootscanState::GetInstance");

	static ApgBootscanState state;
	return &state;
}
