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
#include "ssfMngr.h"
#include "headersCompactor.h"
#include "sysInfoEP.h"
#include "sysInfoCompactor.h"
#include "ssfMngrEP.h"
#include "amsQueue.h"
#include "configParams.h"
#include "amsDebug.h"
#include "coreAmsAdapter.h"
extern "C"
{
#include "ams.h"
}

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
	{COMPONENT_DATA,EP_SYSINFO},
	{CALLBACK_TIMER,EP_SSFMNGR},
	{FS_UPDATE,EP_SSFMNGR},
	{INIT_SYSTEM,EP_SSFMNGR},
	{RESTART_TIMER,EP_SSFMNGR},
	{IMMEDIATE_CALLBACK, EP_SSFMNGR},
	{INIT_CONFIGURATION,EP_CONFIG},
	{NP_PARAM,EP_CONFIG},
	{BOOTUP_DATA,EP_SSFMNGR},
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
	SsfMngrEP      ssfEp;
	sysInfoEP      sysInfo;
	

	
	EpList_[EP_LIVE]   = &live;
	EpList_[EP_APP]    = &iApp;
	EpList_[EP_SIGNAL] = &signal;
	EpList_[EP_CONFIG] = &configEp;
	EpList_[EP_SSFMNGR] = &ssfEp;
	EpList_[EP_SYSINFO] = &sysInfo;

	LiveCompactor      liveComp   (&live);
	iAppCompactor      iAppComp   (&iApp);
	SignalCompactor    signalComp (&signal);
	HeaderCompactor    headerComp (&ssfEp);
	sysInfoCompactor   sysComp    (&sysInfo); 

	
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
* To prevent remove AMS_Initialise() by the linker\compiler
***********************************************************/
extern "C"{
	void SaveOnFunction(AMS_UCHAR priority, OS_EVENT **task_queue)
	{
		if (priority != priority)
		{
			AMS_Initialise(priority,task_queue);
		    AMS_ImmediateCallback((AMS_ULONG)1);
		}
	}
}
/***********************************************************
*
***********************************************************/
extern "C"{
AMS_STATUS AMS_Initialise(AMS_UCHAR priority, OS_EVENT **task_queue)
{
	AMS_DEBUG_DEFINE_FUNC_INFO("AMS_Initialise");
	AMS_DEBUG_INIT;

	*task_queue = AmsQueue::GetInstance()->CreateQueue();

	if(0 == CreateTask(priority))  
	{   
		return AMS_SUCCEEDED;
	}

	AMS_DEBUG_TRACE(("AMS: AMS_Init failed. \n"));

	*task_queue = 0; 
	return AMS_ERROR_FAILURE;
}

/***********************************************************
*
***********************************************************/
AMS_STATUS AMS_ImmediateCallback(AMS_ULONG flag)
{
	AMS_DEBUG_DEFINE_FUNC_INFO("AMS_ImmediateCallback");

	unsigned char buf[1];
	buf[0] = (unsigned char)IMMEDIATE_CALLBACK;

	AMS_DEBUG_TRACE(("AMS: in AMS_ImmediateCallback\n"));
	AmsQueue::GetInstance()->PostPayload(buf,1);

	return AMS_SUCCEEDED;
}
}


    


