#include "config.h"
#include "configEP.h"
#include "eventProcessor.h"
#include "outBuffer.h"
#include "amsEvents.h"
#include "scheduler.h"
#include "liveCompactor.h"
#include "liveEP.h"
#include "iAppCompactor.h"
#include "signalCompactor.h"
#include "signalEP.h"
#include "sysInfoEP.h"
#include "sysInfoCompactor.h"
#include "CFCompactor.h"
#include "ssfMngr.h"
#include "headersCompactor.h"
#include "ssfMngrEP.h"
#include "amsQueue.h"
#include "configParams.h"
#include "amsDebug.h"
#include "coreAmsAdapter.h"
 
AMS_DEBUG_DEFINE_FILE_INFO("ams.cpp");
AMS_DEBUG_DECLARE;
/***********************************************************
*
***********************************************************/
static EventIdMap eventMap_[] = {
	{PROGRAM_OPEN,EP_LIVE},
	{PROGRAM_OFF,EP_LIVE},
	{STREAM_OPEN,EP_LIVE},
	{STREAM_CLOSE,EP_LIVE},
	{SURFING,EP_LIVE},
	{LIVE_TIMERTICK,EP_LIVE},
	{STANDBY_IN,EP_LIVE},
	{STANDBY_OUT,EP_LIVE},
	{APP_START,EP_APP},
	{APP_END,EP_APP},
	{APP_DATA,EP_APP},
	{SIGNAL_LOSS,EP_SIGNAL},
	{SIGNAL_LOCK,EP_SIGNAL},
	{SIGNAL_TIMERTICK,EP_SIGNAL},
	{APG_BOOTSCAN, EP_SIGNAL},
	{APG_BOOTEND, EP_SIGNAL},
	{CALLBACK_TIMER,EP_SSFMNGR},
	{FS_UPDATE,EP_SSFMNGR},
	{INIT_SYSTEM,EP_SSFMNGR},
	{RESTART_TIMER,EP_SSFMNGR},
	{IMMEDIATE_CALLBACK, EP_SSFMNGR},
	{INIT_CONFIGURATION,EP_CONFIG},
	{NP_PARAM,EP_CONFIG},
	{AMS_FILE_DELETE, EP_SYSINFO},
	{CLOSE_CALLBACK_SESSION, EP_SYSINFO},
	{LAST_EVENT,EP_LAST}
};


static EventProcessor *EpList_[EP_LAST];
/***********************************************************
*
***********************************************************/
void GetEvent(EventFilter &ef) {
	ULONG ev;
	OS_PAYLOAD payload;
	USHORT plSize = OS_MAX_PAYLOAD_SIZE;

	do {
		AmsQueue::GetInstance()->PendPayload(&ev, &payload, &plSize); 
		ef.SetEvent(ev, (char*)&payload, plSize);
	} while (!ef.IsEvent());
}

/***********************************************************
*
***********************************************************/
static void ProcessEvent(EventFilter &ef)
{
	for(int i=0; i< LAST_EVENT ; i++)
	{
		if(eventMap_[i].eventId_ == LAST_EVENT)
			return;

		if(ef.GetEventType() == eventMap_[i].eventId_){
			EpList_[eventMap_[i].ep_]->ProcessEvent(ef.GetEvent());
			return ;
		}
	}
}

/***********************************************************
*
***********************************************************/
void AMSMain(void *)
{
	LiveEP         live;
	SignalEP       signal;
	EventProcessor iApp;
	ConfigEP       configEp;
	sysInfoEP      sysInfo;
	SsfMngrEP      ssfEp;

	
	EpList_[EP_LIVE]   = &live;
	EpList_[EP_APP]    = &iApp;
	EpList_[EP_SIGNAL] = &signal;
	EpList_[EP_CONFIG] = &configEp;
	EpList_[EP_SYSINFO] = &sysInfo;
	EpList_[EP_SSFMNGR] = &ssfEp;

	LiveCompactor      liveComp   (&live);
	iAppCompactor      iAppComp   (&iApp);
	SignalCompactor    signalComp (&signal);
	HeaderCompactor    headerComp (&ssfEp);
	sysInfoCompactor   sysComp    (&sysInfo); 
	CFCompactor		   CFComp     (&sysInfo);	


	
	EventFilter ef;
	while(1) {
		GetEvent(ef);
		ProcessEvent(ef);
	}
}

/***********************************************************
*
***********************************************************/
static int CreateTask(AMS_UCHAR priority ) {
	return AmsQueue::GetInstance()->CreateTask(AMSMain, priority);
}

/***********************************************************
*
***********************************************************/
AMS_STATUS AMS_Initialise(AMS_UCHAR priority, OS_EVENT **task_queue)
{
	AMS_DEBUG_DEFINE_FUNC_INFO("AMS_Initialise");
	AMS_DEBUG_INIT;

	*task_queue = AmsQueue::GetInstance()->CreateQueue();

	if(0 == CreateTask(priority))  
	{   
		return AMS_SUCCEEDED;
	}

	AMS_DEBUG_ERROR(("AMS: AMS_Init failed. \n"));

	*task_queue = 0; 
	return AMS_ERROR_FAILURE;
}




    

