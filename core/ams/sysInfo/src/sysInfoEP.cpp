#include "sysInfoEP.h"
#include "observer.h"
#include "amsDebug.h"
#include "amsEvents.h"
#include "config.h"

AMS_DEBUG_DEFINE_FILE_INFO("sysInfoEP.cpp");
/******************************************************
*
******************************************************/
sysInfoEP::sysInfoEP()
{
	AMS_DEBUG_DEFINE_FUNC_INFO("sysInfoEP::sysInfoEP");

	SsfMngr::GetInstance()->AddObserver(this);
	Config::GetInstance()->AddObserver(this);
}

/******************************************************
*
******************************************************/
void sysInfoEP::ProcessEvent(const char *descriptor)
{
	AMS_DEBUG_DEFINE_FUNC_INFO("sysInfoEP::ProcessEvent");

	unsigned char ev = (unsigned char)(descriptor[0] & 0xff);
 
	AMS_DEBUG_TRACE(("event %s\n", getAmsEventName((AmsEvent)ev)));
	EventProcessor::ProcessEvent(descriptor);
}

/************************************************
*
************************************************/
void sysInfoEP::ProcessNotification(unsigned short message)
{
	AMS_DEBUG_DEFINE_FUNC_INFO("sysInfoEP::ProcessNotification");
    char des[1] = {0};

	switch(message)
	{
	case CLOSE_FILE:
		des[0] = (unsigned char)CLOSE_FILE;
		EventProcessor::ProcessEvent(des);
		break;
	case DATA_READY_TO_SEND:
		des[0] = (unsigned char)DATA_READY_TO_SEND;
		EventProcessor::ProcessEvent(des);
		break;
	default:
		break;
	}
}
