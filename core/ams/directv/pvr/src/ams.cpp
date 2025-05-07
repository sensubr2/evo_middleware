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
#include "xadsCompactor.h"
#include "sysInfoEP.h"
#include "sysInfoCompactor.h"
#include "CFCompactor.h"
#include "DvrAdapter.h"
#include "DiskMngCompactor.h"
#include "amsQueue.h"
#include "configParams.h"
#include "amsDebug.h"
#include "coreAmsAdapter.h"
#include "amsApi.h"

//static long Mone1 = 0;
//static long Mone2 = 0;

AMS_DEBUG_DEFINE_FILE_INFO("ams.cpp");
AMS_DEBUG_DECLARE;

/***********************************************************
*AMS for PVR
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
	{PLAY_OPEN,EP_PLAY},
	{PLAY_START,EP_PLAY},
	{PLAY_EOF,EP_PLAY},
	{OFFSET,EP_PLAY},
	{SPEED,EP_PLAY},
	{PLAY_OFF,EP_PLAY},
	{PLAY_TIMERTICK,EP_PLAY},
	{PLAY_SUSPECTED_TIMERTICK,EP_PLAY},
	{RB_RECORDING_START, EP_DVR},
	{RECORDING_STOP,EP_DVR},
	{RECORDING_START,EP_DVR},
	{CUT_AND_SAVE,EP_DVR},
	{DELETE_PROG,EP_DVR},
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
#ifdef AMS_FEATURE_XADS
	{LOG_ADN_DATA,EP_XADS},
	{ADD_SUBSTITUTION_REC,EP_XADS},
	{ADD_SUBSTITUTION_DEL,EP_XADS},
#endif
	{AMS_FILE_DELETE, EP_SYSINFO},
	{CLOSE_CALLBACK_SESSION, EP_SYSINFO},
	{LAST_EVENT,EP_LAST}
};

static EventProcessor *EpList_[EP_LAST];
static int isPvrModeEnabled = 1;

/***********************************************************
* To enable link in non DVR Lite system
***********************************************************/
extern "C"{
int AMS_IsPvrModeEnabled(){
	return isPvrModeEnabled;
}
}

/***********************************************************
*
***********************************************************/
void GetEvent(EventFilter &ef)
{
	AMS_DEBUG_DEFINE_FUNC_INFO("GetEvent");

	ULONG ev;
	OS_PAYLOAD payload;
	USHORT plSize = OS_MAX_PAYLOAD_SIZE;

	do {
		AmsQueue::GetInstance()->PendPayload(&ev, &payload, &plSize);
		    // Mone1++; 
		ef.SetEvent(ev, (char*)&payload, plSize);
	} while (!ef.IsEvent());
}

/***********************************************************
*
***********************************************************/
static void ProcessEvent(EventFilter &ef)
{
	AMS_DEBUG_DEFINE_FUNC_INFO("ProcessEvent");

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
	AMS_DEBUG_DEFINE_FUNC_INFO("AMSMain");

	AMS_DEBUG_TRACE(("started.\n"));
	PscClient::GetInstance()->Init();
	PlayAdapter playAdapter;
	DvrAdapter  dvrAdapter;

	LiveEP         live;
	PlayEP         play;
	SignalEP       signal;
	EventProcessor iApp;
	EventProcessor dvr;
	sysInfoEP      sysInfo;
	ConfigEP       configEp;
	SsfMngrEP      ssfEp;
    
	EpList_[EP_LIVE]    = &live;
	EpList_[EP_PLAY]    = &play;
	EpList_[EP_DVR]     = &dvr;
	EpList_[EP_APP]     = &iApp;
	EpList_[EP_SIGNAL]  = &signal;
	EpList_[EP_CONFIG]  = &configEp;
	EpList_[EP_SSFMNGR] = &ssfEp; 
	EpList_[EP_SYSINFO] = &sysInfo;

	LiveCompactor      liveComp   (&live);
	iAppCompactor      iAppComp   (&iApp);
	PlayCompactor      playComp   (&play);
	DVRCompactor       dvrComp    (&dvr);
	SignalCompactor    signalComp (&signal);
	DiskMngCompactor   diskMngComp(&ssfEp);
    HeaderCompactor    headerComp (&ssfEp);
    sysInfoCompactor   sysComp    (&sysInfo); 
    CFCompactor		   CFComp     (&sysInfo);	

#ifdef AMS_FEATURE_XADS
	EventProcessor xads;
	EpList_[EP_XADS] 	= &xads; 
	XadsCompactor	   xadsComp	  (&xads);
#endif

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

	AMS_DEBUG_TRACE(("AMS_Initialise priority = %d\n", priority ));
	AMS_DEBUG_TRACE(("AMS_Initialise task_queue = %d\n", *task_queue ));

	if(0 == CreateTask(priority))  
	{   
		AMS_DEBUG_TRACE(("Success.\n"));
		return AMS_SUCCEEDED;
	}

	AMS_DEBUG_ERROR(("Failed.\n"));

	*task_queue = 0; 
	return AMS_ERROR_FAILURE;
}

/***********************************************************
*
***********************************************************/
void AMS_LogAdnData(unsigned short ADNLen, unsigned char* ADNdata)
{
	AMS_DEBUG_DEFINE_FUNC_INFO("AMS_LogAdnData");
	
	unsigned char buf[MAX_AMS_DESC_SIZE];
	OutBufferBe b(buf);
	int i = 0;

	b.SetIdx(ADNLen);

	b   << (unsigned char)LOG_ADN_DATA
		<< ADNLen
		<< (char*)ADNdata;

#ifdef AMS_DEBUG
    AMS_DEBUG_TRACE(("===========================================\n"));
	AMS_DEBUG_TRACE(("ADN Data reached \n"));
	AMS_DEBUG_RESET_BUF;
	for (i = 0; i < ADNLen; i++)
	{
		AMS_DEBUG_ADD_2_BUF(("%02x", ADNdata[i] & 0xFF));
	}
    AMS_DEBUG_OUT_TRACE;
	AMS_DEBUG_TRACE(("==========================================\n"));
#endif

	AmsQueue::GetInstance()->PostPayload(buf,b.GetBufLength());
	return;
}

/***********************************************************
*
***********************************************************/
void AMS_ReportSubstitutionRecorded(unsigned long AdInstanceID)
{
	AMS_DEBUG_DEFINE_FUNC_INFO("AMS_ReportSubstitutionRecorded");

	AmsEvent ev = ADD_SUBSTITUTION_REC;
	unsigned char payload[MAX_AMS_DESC_SIZE];
	OutBufferBe b(payload);

	b << (unsigned char)ev
		<< AdInstanceID;

	AMS_DEBUG_TRACE(("event %s AdInstanceID = 0x%08X\n",
	getAmsEventName(ev), AdInstanceID));

	AmsQueue::GetInstance()->PostPayload( payload, b.GetBufLength() );
}

/***********************************************************
*
***********************************************************/
void AMS_ReportSubstitutionDeleted(unsigned long AdInstanceID)
{
	AMS_DEBUG_DEFINE_FUNC_INFO("AMS_ReportSubstitutionDeleted");

	AmsEvent ev = ADD_SUBSTITUTION_DEL;
	unsigned char payload[MAX_AMS_DESC_SIZE];
	OutBufferBe b(payload);

	b << (unsigned char)ev
		<< AdInstanceID;

	AMS_DEBUG_TRACE(("event %s AdInstanceID = 0x%08X\n",
		getAmsEventName(ev), AdInstanceID));

	AmsQueue::GetInstance()->PostPayload( payload, b.GetBufLength() );
}
