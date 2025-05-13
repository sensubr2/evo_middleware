#include <play/inc/playEP.h>
#include <play/inc/playState.h>
#include "amsDebug.h"

AMS_DEBUG_DEFINE_FILE_INFO("playEP.cpp");
/******************************************************
*
******************************************************/
PlayEP::PlayEP()
{
	AMS_DEBUG_DEFINE_FUNC_INFO("PlayEP::PlayEP");

	state_ = InitPlayState::GetInstance();
	SsfMngr::GetInstance()->AddObserver(this);
}

/******************************************************
*
******************************************************/
void PlayEP::ProcessEvent(const char *descriptor)
{
	AMS_DEBUG_DEFINE_FUNC_INFO("PlayEP::ProcessEvent");

	AMS_DEBUG_TRACE(("In play process event = %d\n",(descriptor[0] & 0xff)));
	switch((descriptor[0] & 0xff))
	{
	case PLAY_OPEN:
		state_ =  state_->PlayOpen(descriptor, GetDefualtCompactor());
		break;
	case PLAY_START:
		SetCurrentState(state_->PlayStart(descriptor, GetDefualtCompactor()));
		break;
	case OFFSET:
		SetCurrentState(state_->PlayOffset(descriptor, GetDefualtCompactor()));
		break;
	case SPEED:
		SetCurrentState(state_->PlaySpeed(descriptor, GetDefualtCompactor()));
		break;
	case PLAY_EOF:
		SetCurrentState(state_->PlayEof(descriptor, GetDefualtCompactor()));
		break;
	case PLAY_START_PDL:
		SetCurrentState(state_->PlayStart(descriptor, GetDefualtCompactor()));
		break;
	case OFFSET_PDL:
		SetCurrentState(state_->PlayOffset(descriptor, GetDefualtCompactor()));
		break;
	case SPEED_PDL:
		SetCurrentState(state_->PlaySpeed(descriptor, GetDefualtCompactor()));
		break;
	case PLAY_OFF_PDL:
		SetCurrentState(state_->PlayStop(descriptor, GetDefualtCompactor()));
		break;
	case PLAY_EOF_PDL:
		SetCurrentState(state_->PlayEof(descriptor, GetDefualtCompactor()));
		break;
	case PLAY_OFF:
		SetCurrentState(state_->PlayOff(descriptor, GetDefualtCompactor()));
        break;
	case PLAY_TIMERTICK:
		SetCurrentState(state_->TimerTick(descriptor, GetDefualtCompactor()));
		break;
	case PLAY_SUSPECTED_TIMERTICK:
		SetCurrentState(state_->SuspetecTimerTick(descriptor, GetDefualtCompactor()));
		break;
	case PLAY_OPEN_IMMEDIATE:
		SetCurrentState(state_->PlayOpenImmediate(descriptor, GetDefualtCompactor()));
		break;
	case PLAY_OPEN_MIN_DURATION:
		SetCurrentState(state_->PlayOpenMinDuration(descriptor, GetDefualtCompactor()));
		break;
	default:
		break;
	}
}

/************************************************
*
************************************************/
void PlayEP::ProcessNotification(unsigned short message)
{
	AMS_DEBUG_DEFINE_FUNC_INFO("PlayEP::ProcessNotification");

	switch(message)
	{
	case CLOSE_FILE:
		GetDefualtCompactor()->ResetData();
		break;
	default:
		break;
	}
}
