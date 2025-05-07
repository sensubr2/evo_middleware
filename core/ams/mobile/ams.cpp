#include <framework/inc/eventProcessor.h>
#include <framework/inc/outBuffer.h>
#include <framework/inc/amsEvents.h>
#include <config/inc/config.h>
#include <config/inc/configEP.h>
#include <live/inc/liveCompactor.h>
#include <live/inc/liveEP.h>
#include <signal/inc/signalCompactor.h>
#include <signal/inc/signalEP.h>
#include <ssfmngr/inc/ssfMngr.h>
#include <ssfmngr/inc/headersCompactor.h>
#include <ssfmngr/inc/ssfMngrEP.h>
#include "amsQueue.h"
#include "configParams.h"
#include "amsDebug.h"
#include "ams.h"


/***********************************************************
*
***********************************************************/
static EventIdMap eventMap_[] = {
	{PROGRAM_OPEN,EP_LIVE},
	{PROGRAM_OFF,EP_LIVE},
	{LIVE_TIMERTICK,EP_LIVE},
	{STANDBY_IN,EP_LIVE},
	{STANDBY_OUT,EP_LIVE},
	{SIGNAL_LOSS,EP_SIGNAL},
	{SIGNAL_LOCK,EP_SIGNAL},
	{SIGNAL_TIMERTICK,EP_SIGNAL},
	{CALLBACK_TIMER,EP_SSFMNGR},
	{FS_UPDATE,EP_SSFMNGR},
	{INIT_SYSTEM,EP_SSFMNGR},
	{RESTART_TIMER,EP_SSFMNGR},
	{IMMEDIATE_CALLBACK, EP_SSFMNGR},
	{INIT_CONFIGURATION,EP_CONFIG},
	{NP_PARAM,EP_CONFIG},
	{LAST_EVENT,EP_LAST}
};

static EventProcessor *EpList_[EP_LAST];


    LiveEP         live;
	SignalEP       signal;
	ConfigEP       configEp;
	SsfMngrEP      ssfEp;

	
	LiveCompactor      liveComp   (&live);
	SignalCompactor    signalComp (&signal);
	HeaderCompactor    headerComp (&ssfEp);

	

/***********************************************************
*
***********************************************************/
AMSStatus AMS_Event(unsigned char source, short length,	unsigned char *ev)
{
	EpList_[EP_LIVE]   = &live;
	EpList_[EP_SIGNAL] = &signal;
	EpList_[EP_CONFIG] = &configEp;
	EpList_[EP_SSFMNGR] = &ssfEp;

	AmsEvent amsEv = (AmsEvent)ev[0];

	if (source == VERIFIER) {
		SsfMngr::GetInstance()->Forward();
		return AMS_SUCCESS;
	}

	for(int i=0; i< LAST_EVENT ; i++) {
		if(eventMap_[i].eventId_ == LAST_EVENT)
			return AMS_FAILURE;
		else if( amsEv == eventMap_[i].eventId_)
			EpList_[eventMap_[i].ep_]->ProcessEvent((char*)ev);
	}

	//SsfMngr::GetInstance()->Write(length, (char*)ev);

	return AMS_SUCCESS;
}
