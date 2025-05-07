#include "liveState.h"
#include "liveEP.h"
#include "observer.h"
#include "amsDebug.h"
#include "amsEvents.h"

AMS_DEBUG_DEFINE_FILE_INFO("liveEP.cpp");
/******************************************************
*
******************************************************/
LiveEP::LiveEP()
{
	AMS_DEBUG_DEFINE_FUNC_INFO("LiveEP::LiveEP");

	state_ = InitState::GetInstance();
	SsfMngr::GetInstance()->AddObserver(this);
}

/******************************************************
*
******************************************************/
void LiveEP::ProcessEvent(const char *descriptor)
{
	AMS_DEBUG_DEFINE_FUNC_INFO("LiveEP::ProcessEvent");

	unsigned char ev = (unsigned char)(descriptor[0] & 0xff);
 
	AMS_DEBUG_TRACE(("event %s\n", getAmsEventName((AmsEvent)ev)));
	switch(ev)
	{
	case PROGRAM_OPEN: 
		SetCurrentState(state_->ProgramOpen(descriptor, GetDefualtCompactor()));
		break;
	case PROGRAM_OFF:
		SetCurrentState(state_->ProgramOff(descriptor, GetDefualtCompactor()));
		break;
	case STREAM_OPEN:
		SetCurrentState(state_->StreamOpen(descriptor, GetDefualtCompactor()));
		break;
	case STREAM_CLOSE:
		SetCurrentState(state_->StreamClose(descriptor, GetDefualtCompactor()));
		break;
	case VIDEO_STATUS:
		SetCurrentState(state_->VideoStatus(descriptor, GetDefualtCompactor()));
		break;
	case STANDBY_IN:
	case STANDBY_OUT:
		SetCurrentState(state_->Standby(descriptor, GetDefualtCompactor()));
		break;
	case LIVE_TIMERTICK:
		SetCurrentState(state_->TimerTick(descriptor, GetDefualtCompactor()));
		break;
	case LIVE_OFF:
		SetCurrentState(state_->LiveOff(descriptor, GetDefualtCompactor()));
		break;
	case APP_START: //new liveEP handles app start (avram)
		SetCurrentState(state_->Application(descriptor, GetDefualtCompactor()));
		break;
	default:
		break;
	}
}

/************************************************
*
************************************************/
void LiveEP::ProcessNotification(unsigned short message)
{
	AMS_DEBUG_DEFINE_FUNC_INFO("LiveEP::ProcessNotification");

	switch(message)
	{
	case CLOSE_FILE:
		GetDefualtCompactor()->ResetData();
		break;
	default:
		break;
	}
}
