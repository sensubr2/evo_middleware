#include <signal/inc/signalEP.h>
#include "amsDebug.h"

AMS_DEBUG_DEFINE_FILE_INFO("signalEP.cpp");
/************************************************************************/
/*                                                                      */
/************************************************************************/
void SignalEP::ProcessEvent(const char *descriptor)
{
	AMS_DEBUG_DEFINE_FUNC_INFO("SignalEP::ProcessEvent");

	switch((descriptor[0] & 0xff)){
		case APG_BOOTEND:
			SetCurrentState(ApgBootendState::GetInstance());
			state_->PrintName("APG_BOOTEND\n");
			break;
		case APG_BOOTSCAN:
			SetCurrentState(ApgBootscanState::GetInstance());
			state_->PrintName("APG_BOOTSCAN\n");
			break;
		case SIGNAL_LOSS:
			state_->PrintName("SIGNAL_LOSS\n");
			state_->SignalLoss(descriptor, GetDefualtCompactor());
			break;
		case SIGNAL_LOCK:
			state_->PrintName("SIGNAL_LOCK\n");
			state_->SignalLock(descriptor, GetDefualtCompactor());
			break;
		case SIGNAL_TIMERTICK:
			state_->PrintName("SIGNAL_TIMERTICK\n");
			state_->TimerTick(descriptor, GetDefualtCompactor());
			break;
		default:
			break;
	}
}
