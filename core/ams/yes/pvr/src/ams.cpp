#include "config.h"
#include "configEP.h"
#include "eventProcessor.h"
#include "outBuffer.h"
#include "amsEvents.h"
#include "scheduler.h"
#include "PscAdapter.h"
#include "PscClient.h"
#include "liveCompactor.h"
#include "liveEP.h"
#include "iAppCompactor.h"
#include "signalCompactor.h"
#include "signalEP.h"
#include "ssfMngr.h"
#include "headersCompactor.h"
#include "ssfMngrEP.h"
#include "playEP.h"
#include "PlayAdapter.h"
#include "playCompactor.h"
#include "dvrCompactor.h"
#include "DvrAdapter.h"
#include "DiskMngCompactor.h"
#include "amsQueue.h"
#include "configParams.h"
#include "amsDebug.h"
#include "coreAmsAdapter.h"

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
	{LIVE_OFF,EP_LIVE},
	{PLAY_OPEN_IMMEDIATE,EP_PLAY},
	{OFFSET,EP_PLAY},
	{SPEED,EP_PLAY},
	{PLAY_OFF,EP_PLAY},
	{PLAY_TIMERTICK,EP_PLAY},
	{RB_RECORDING_START, EP_DVR},
	{RECORD,EP_DVR},
	{DELETE_PROG,EP_DVR},
	{APP_START,EP_APP},
	{APP_END,EP_APP},
	{APP_DATA,EP_APP},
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
/***********************************************************
*
***********************************************************/
void GetEvent(EventFilter &ef) {
	ULONG ev;
	OS_PAYLOAD payload;
	USHORT plSize = OS_MAX_PAYLOAD_SIZE;

	do {
		AmsQueue::GetInstance()->PendPayload(&ev, &payload, &plSize);
		AMS_Debug(("AMS: PendPayload ev = %02x \n", ev));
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
			AMS_Debug(("AMS: ProcessEvent ev = %02x \n", ef.GetEvent()));
			return ;
		}
	}
}

/***********************************************************
*
***********************************************************/
void AMSMain(void *)
{
	AMS_Debug(("AMS: AMSMain started. \n"));
	PscClient::GetInstance()->Init();
	PlayAdapter playAdapter;
	DvrAdapter  dvrAdapter;

	LiveEP         live;
	PlayEP         play;
	SignalEP       signal;
	EventProcessor iApp;
	EventProcessor dvr;
	ConfigEP       configEp;
	SsfMngrEP      ssfEp;

	EpList_[EP_LIVE]    = &live;
	EpList_[EP_PLAY]    = &play;
	EpList_[EP_DVR]     = &dvr;
	EpList_[EP_APP]     = &iApp;
	EpList_[EP_SIGNAL]  = &signal;
	EpList_[EP_CONFIG]  = &configEp;
	EpList_[EP_SSFMNGR] = &ssfEp; 

	LiveCompactor      liveComp   (&live);
	iAppCompactor      iAppComp   (&iApp);
	PlayCompactor      playComp   (&play);
	DVRCompactor       dvrComp    (&dvr);
	SignalCompactor    signalComp (&signal);
	DiskMngCompactor   diskMngComp(&ssfEp, XQUOTA_ID_NETWORK);
	HeaderCompactor    headerComp (&ssfEp);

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
			AMS_Initialise(priority,task_queue);

	}
}

/***********************************************************
*
***********************************************************/
extern "C"{
AMS_STATUS AMS_Initialise(AMS_UCHAR priority, OS_EVENT **task_queue)
{
	*task_queue = AmsQueue::GetInstance()->CreateQueue();

	if(0 == CreateTask(priority))  
	{   
		return AMS_SUCCEEDED;
	}

	AMS_Debug(("AMS: AMS_Init failed. \n"));

	SaveOnFunction(priority, task_queue);

	*task_queue = 0; 
	return AMS_ERROR_FAILURE;
}
}

/***********************************************************
*
***********************************************************/
AMS_STATUS AMS_ImmediateCallback(AMS_ULONG flag)
{
	unsigned char buf[1];
	buf[0] = (unsigned char)IMMEDIATE_CALLBACK;

	AMS_Debug(("AMS: in AMS_ImmediateCallback\n"));
	AmsQueue::GetInstance()->PostPayload(buf,1);

	return AMS_SUCCEEDED;
}