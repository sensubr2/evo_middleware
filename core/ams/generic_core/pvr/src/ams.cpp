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
#include "sysInfoEP.h"
#include "sysInfoCompactor.h"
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
#include "xadsCompactor.h"
#include "amsAPI.h"
extern "C" {
#include "ams_init_api.h"
}

AMS_DEBUG_DEFINE_FILE_INFO("ams.cpp");
AMS_DEBUG_DECLARE;
/***********************************************************
*AMS for PVR
***********************************************************/
static EventIdMap eventMap_[] = {
#ifdef	AMS_WITH_LIVE
	{PROGRAM_OPEN,EP_LIVE},
	{PROGRAM_OFF,EP_LIVE},
	{STREAM_OPEN,EP_LIVE},
	{STREAM_CLOSE,EP_LIVE},
	{SURFING,EP_LIVE},
	{LIVE_TIMERTICK,EP_LIVE},
	{STANDBY_IN,EP_LIVE},
	{STANDBY_OUT,EP_LIVE},
	{LIVE_OFF,EP_LIVE},
#endif
#ifdef	AMS_WITH_PLAYBACK
	{PLAY_OPEN_IMMEDIATE,EP_PLAY},
	{PLAY_START,EP_PLAY},
	{OFFSET,EP_PLAY},
	{SPEED,EP_PLAY},
	{PLAY_OFF,EP_PLAY},
	{PLAY_EOF,EP_PLAY},
	{PLAY_START_PDL,EP_PLAY},
	{OFFSET_PDL,EP_PLAY},
	{SPEED_PDL,EP_PLAY},
	{PLAY_OFF_PDL,EP_PLAY},
	{PLAY_EOF_PDL,EP_PLAY},
	{PLAY_TIMERTICK,EP_PLAY},
#endif
#ifdef AMS_WITH_DVR
	{RB_RECORDING_START, EP_DVR},
	{RECORDING_STOP,EP_DVR},
	{RECORDING_START,EP_DVR},
	{CUT_AND_SAVE,EP_DVR},
	{DELETE_PROG,EP_DVR},
	{VOD_DOWNLOAD,EP_DVR},
	{VOD_PURCHASE,EP_DVR},
	{VOD_BOOKING,EP_DVR},
	{STOP_DVR,EP_DVR},
#endif
#ifdef	AMS_WITH_APP
	{APP_START,EP_APP},
	{APP_END,EP_APP},
	{APP_DATA,EP_APP},
#endif
#ifdef	AMS_WITH_SIGNAL
	{SIGNAL_LOSS,EP_SIGNAL},
	{SIGNAL_LOCK,EP_SIGNAL},
	{SIGNAL_TIMERTICK,EP_SIGNAL},
#endif
#ifdef AMS_WITH_SYSINFO
	{COMPONENT_DATA,EP_SYSINFO},
#endif
	{CALLBACK_TIMER,EP_SSFMNGR},
	{FS_UPDATE,EP_SSFMNGR},
	{INIT_SYSTEM,EP_SSFMNGR},
	{RESTART_TIMER,EP_SSFMNGR},
	{IMMEDIATE_CALLBACK, EP_SSFMNGR},
	{RANDOMIZE_TIMER_CALLBACK, EP_SSFMNGR},
	{INIT_CONFIGURATION,EP_CONFIG},
	{NP_PARAM,EP_CONFIG},
#ifdef	AMS_WITH_XADS
	{SUBSTITUTION_PLAY,EP_XADS},
	{SUBSTITUTION_FAILURE,EP_XADS},
	{SPLICE_FAILURE,EP_XADS},
	{EVALUATION_FAILURE,EP_XADS},
	{ADT_UPDATE,EP_XADS},
	{ATTRIBUTE_UPDATE,EP_XADS},
	{ADD_SUBSTITUTION_REC,EP_XADS},
#endif
	{BOOTUP_DATA,EP_SSFMNGR},
	{LAST_EVENT,EP_LAST}
};

static EventProcessor *EpList_[EP_LAST];
static int isXiniInitializationCalled = 0;
static int isCoreInitializationCalled = 0;
static int isPvrModeEnabled = 0;

#ifdef AMS_REGISTER_FOR_XTV_ACTIVITY

XULONG m_UserHandle;

#endif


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

		if(ef.GetEventType() == eventMap_[i].eventId_)
		{
			if( EpList_[eventMap_[i].ep_] != 0 )
			{
				EpList_[eventMap_[i].ep_]->ProcessEvent(ef.GetEvent());
			}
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
#ifndef FEATURE_USB_XTVLITE 
	PscClient::GetInstance()->Init();
#endif
	PlayAdapter playAdapter;
	DvrAdapter  dvrAdapter;

	LiveEP         live;
	PlayEP         play;
#ifdef AMS_WITH_SIGNAL
	SignalEP       signal;
#endif /* AMS_WITH_SIGNAL */
	EventProcessor iApp;
	EventProcessor dvr;
	ConfigEP       configEp;
	SsfMngrEP      ssfEp;
	EventProcessor xads;
        sysInfoEP      sysInfo;

	EpList_[EP_LIVE]    = &live;
	EpList_[EP_PLAY]    = &play;
	EpList_[EP_DVR]     = &dvr;
	EpList_[EP_APP]     = &iApp;
#ifdef AMS_WITH_SIGNAL
	EpList_[EP_SIGNAL]  = &signal;
#endif /* AMS_WITH_SIGNAL */
	EpList_[EP_CONFIG]  = &configEp;
	EpList_[EP_SSFMNGR] = &ssfEp; 
	EpList_[EP_XADS] 	= &xads; 
        EpList_[EP_SYSINFO] = &sysInfo;

	LiveCompactor		liveComp	(&live);
	iAppCompactor		iAppComp	(&iApp);
	PlayCompactor		playComp	(&play);
	DVRCompactor		dvrComp		(&dvr, &dvrAdapter);
#ifdef AMS_WITH_SIGNAL
	SignalCompactor		signalComp	(&signal);
#endif /* AMS_WITH_SIGNAL */
	XadsCompactor		xadsComp	(&xads);
	DiskMngCompactor	diskMngComp	(&ssfEp);
	HeaderCompactor		headerComp	(&ssfEp);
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
static int CreateTask(AMS_UCHAR priority )
{
	for( int i = 0; i < EP_LAST; i++ )
	{
		EpList_[ i ] = 0;
	}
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
	AMS_DEBUG_DEFINE_FUNC_INFO("AMS_Initialise");

	XSTATUS     xstatus                             = XSTATUS_ERROR;
	XSTATUS     error_status                        = XSTATUS_OK;
	XUCHAR      data[XUTIL_MAX_FATAL_ERROR_STATUS]  = {0};
	XDATA       fatal_error                         = {0};
	AMS_DEBUG_INIT;



	AMS_DEBUG_TRACE(("AMS_Initialise priority = %d\n", priority ));
	AMS_DEBUG_TRACE(("AMS_Initialise task_queue = %d\n", *task_queue ));
	/*Support for degraded mode to check the xutil fatal error before creating the AMS task */
	fatal_error.data    = data       ;
	fatal_error.length  = XUTIL_MAX_FATAL_ERROR_STATUS   ;

	xstatus = XUTIL_GetFatalErrorStatus(&fatal_error);
	memcpy(&error_status, fatal_error.data,sizeof(XSTATUS));
	AMS_DEBUG_TRACE((" client err = %d\n", fatal_error.data));
	
	if((XSTATUS_ERROR == xstatus) || (XSTATUS_DISK_FAIL == error_status))
	{
		AMS_DEBUG_ERROR((" DISK FAIL ERROR \n"));
	}
	else
	{
		*task_queue = AmsQueue::GetInstance()->CreateQueue();
		if(0 == CreateTask(priority))  
		{  
#ifdef FEATURE_USB_XTVLITE 
			if(isXiniInitializationCalled == 1){
				PscClient::GetInstance()->Init();
				PscClient::GetInstance()->InitPvr();
				isPvrModeEnabled = 1;
			}
			isCoreInitializationCalled = 1;
#else
			isPvrModeEnabled = 1;
#endif
			
			AMS_DEBUG_TRACE(("Success.\n"));
			return AMS_SUCCEEDED;
		}
	}

	AMS_DEBUG_ERROR(("Failed.\n"));

	SaveOnFunction(priority, task_queue);

	*task_queue = 0; 
	AMS_DEBUG_ERROR(("AMS_ERROR_FAILURE.\n"));

	return AMS_ERROR_FAILURE;
}

AMS_STATUS AMS_EnterMode(XSYSTEM_MODE_BITMASK mode,
			  XSYSTEM_MODE_ACTION 	action,
			  XINIT_CHANGE_MODE_CALLBACK cb_func,
			  XULONG	compTag)
{
	AMS_DEBUG_DEFINE_FUNC_INFO("AMS_EnterMode");
	AMS_DEBUG_TRACE(("mode = %d, action = %d, cb_func = 0x%x, compTag = %d\n", 
		mode, action, cb_func, compTag));
	AMS_STATUS stat = AMS_SUCCEEDED;

#ifdef AMS_REGISTER_FOR_XTV_ACTIVITY

	XSTATUS rStatus = XSTATUS_ERROR;
#endif
	
	if ((mode & (E_XMODE_PVR)) != 0) 
	{
		if(action == E_XMODE_ACTION_RUN)
		{
			if(isCoreInitializationCalled == 1){
				PscClient::GetInstance()->Init();
				PscClient::GetInstance()->InitPvr();
				isPvrModeEnabled = 1;

#ifdef AMS_REGISTER_FOR_XTV_ACTIVITY
						/*Register AMS as client in XTV for HDD safety remove*/
	    			rStatus = XINIT_RegisterCommandFuncs((XCHAR *)AMS_CLIENT_NAME, 
					{(NULL), (&AMS_StopXTVDeviceActivity)}, NULL, &m_UserHandle);
					AMS_DEBUG_TRACE(("registered client = %u status = %d\n", m_UserHandle, rStatus));
#endif


			}
			isXiniInitializationCalled = 1;
		}
	}
	else
	{
		isPvrModeEnabled = 0;
	}
	return stat;
}

int AMS_IsPvrModeEnabled(){
	return isPvrModeEnabled;
}

void AMS_SetPvrModeDisable(){
	isPvrModeEnabled = 0;
}

AMS_STATUS AMS_Init()
{
	AMS_STATUS stat = AMS_SUCCEEDED;
	return stat;
}

#ifdef AMS_REGISTER_FOR_XTV_ACTIVITY

XSTATUS AMS_StopXTVDeviceActivity (XDEVMAN_PHYSICAL_DEVICE_HANDLE hPhyDevice,
                                          XINIT_STOP_DEVICE_REASON reason,
                                          XULONG userData)
{
	AMS_DEBUG_DEFINE_FUNC_INFO("AMS_StopXTVDeviceActivity");
	
	AmsEvent ev = STOP_DVR;
	unsigned char payload[MAX_AMS_DESC_SIZE];
	OutBufferBe b(payload);
	
	b << (unsigned char)ev
      << hPhyDevice
      << m_UserHandle;

	AMS_DEBUG_TRACE(("reason = %d m_UserHandle %d hPhyDevice = %d event %s \n", reason,
		m_UserHandle, hPhyDevice, getAmsEventName(ev)));
	/*posting STOP_DVR event in AMS task.*/
	AmsQueue::GetInstance()->PostPayload( payload, b.GetBufLength() );
	
    return (XSTATUS_ASYNCHRONOUS);
}

#endif
}

/***********************************************************
*
***********************************************************/
AMS_STATUS AMS_ImmediateCallback(AMS_ULONG flag)
{
	AMS_DEBUG_DEFINE_FUNC_INFO("AMS_ImmediateCallback");

	unsigned char buf[1];
	buf[0] = (unsigned char)IMMEDIATE_CALLBACK;

	AMS_DEBUG_TRACE(("in AMS_ImmediateCallback\n"));
	AmsQueue::GetInstance()->PostPayload(buf,1);

	return AMS_SUCCEEDED;
}

/***********************************************************
*
***********************************************************/
void AMS_ReportPlaySubstitution(unsigned long AdID)
{
	AMS_DEBUG_DEFINE_FUNC_INFO("AMS_ReportPlaySubstitution");

	AmsEvent ev = SUBSTITUTION_PLAY;
	unsigned char payload[MAX_AMS_DESC_SIZE];
	OutBufferBe b(payload);
	
	b << (unsigned char)ev
      << AdID;

	/* Hmm... delete trace after first integration!!! */
	AMS_DEBUG_TRACE(("event %s AdID = 0x%08X \n", getAmsEventName(ev), AdID));

	AmsQueue::GetInstance()->PostPayload( payload, b.GetBufLength() );
}

/***********************************************************
*
***********************************************************/
void AMS_ReportSubstitutionFailure(unsigned long AdID, unsigned char FailureReason)
{
	AMS_DEBUG_DEFINE_FUNC_INFO("AMS_ReportSubstitutionFailure");

	AmsEvent ev = SUBSTITUTION_FAILURE;
	unsigned char payload[MAX_AMS_DESC_SIZE];
	OutBufferBe b(payload);
	
	b << (unsigned char)ev
      << AdID
	  << FailureReason;

	/* Hmm... delete trace after first integration!!! */
	AMS_DEBUG_TRACE(("event %s AdID = 0x%08X \n", getAmsEventName(ev), AdID));

	AmsQueue::GetInstance()->PostPayload( payload, b.GetBufLength() );
}
/*******************************************************************************
 *
 ******************************************************************************/
extern void AMS_SpliceFailure()
{
	AMS_DEBUG_DEFINE_FUNC_INFO("AMS_SpliceFailure");

	AmsEvent ev = SPLICE_FAILURE;
	unsigned char payload[MAX_AMS_DESC_SIZE];
	OutBufferBe b(payload);
	
	b << (unsigned char)ev;

	/* Hmm... delete trace after first integration!!! */
	AMS_DEBUG_TRACE(("event %s\n", getAmsEventName(ev)));

	AmsQueue::GetInstance()->PostPayload( payload, b.GetBufLength() );
}
/*******************************************************************************
 *
 ******************************************************************************/
extern void AMS_EvaluationFailure( unsigned char ADT_Version, unsigned short AttributeID )
{
	AMS_DEBUG_DEFINE_FUNC_INFO("AMS_EvaluationFailure");

	AmsEvent ev = EVALUATION_FAILURE;
	unsigned char payload[MAX_AMS_DESC_SIZE];
	OutBufferBe b(payload);
	
	b << (unsigned char)ev
      << ADT_Version
	  << AttributeID;

	/* Hmm... delete trace after first integration!!! */
	AMS_DEBUG_TRACE(("event %s ADT_Version = 0x%02X, AttributeID = 0x%04X\n",
					getAmsEventName(ev), ADT_Version, AttributeID));

	AmsQueue::GetInstance()->PostPayload( payload, b.GetBufLength() );
}
/*******************************************************************************
 *
 ******************************************************************************/
extern void AMS_ADT_Update( unsigned char ADT_Version )
{
	AMS_DEBUG_DEFINE_FUNC_INFO("AMS_ADT_Update");

	AmsEvent ev = ADT_UPDATE;
	unsigned char payload[MAX_AMS_DESC_SIZE];
	OutBufferBe b(payload);
	
	b << (unsigned char)ev
      << ADT_Version;

	/* Hmm... delete trace after first integration!!! */
	AMS_DEBUG_TRACE(("event %s ADT_Version = 0x%02X\n", getAmsEventName(ev), ADT_Version));

	AmsQueue::GetInstance()->PostPayload( payload, b.GetBufLength() );
}
/*******************************************************************************
 *
 ******************************************************************************/
extern void AMS_AttributeUpdate( unsigned char ADT_Version, unsigned short AttributeID )
{
	AMS_DEBUG_DEFINE_FUNC_INFO("AMS_AttributeUpdate");

	AmsEvent ev = ATTRIBUTE_UPDATE;
	unsigned char payload[MAX_AMS_DESC_SIZE];
	OutBufferBe b(payload);
	
	b << (unsigned char)ev
      << ADT_Version
	  << AttributeID;

	/* Hmm... delete trace after first integration!!! */
	AMS_DEBUG_TRACE(("event %s ADT_Version = 0x%02X, AttributeID = 0x%04X\n",
					getAmsEventName(ev), ADT_Version, AttributeID));

	AmsQueue::GetInstance()->PostPayload( payload, b.GetBufLength() );
}
/*******************************************************************************
 *
 ******************************************************************************/
extern void AMS_ReportSubstitutionRecorded(unsigned long AdInstanceID)
{
	AMS_DEBUG_DEFINE_FUNC_INFO("AMS_ReportSubstitutionRecorded");

	AmsEvent ev = ADD_SUBSTITUTION_REC;
	unsigned char payload[MAX_AMS_DESC_SIZE];
	OutBufferBe b(payload);
	
	b << (unsigned char)ev
      << AdInstanceID;

	/* Hmm... delete trace after first integration!!! */
	AMS_DEBUG_TRACE(("event %s AdInstanceID = 0x%08X\n",
					getAmsEventName(ev), AdInstanceID));

	AmsQueue::GetInstance()->PostPayload( payload, b.GetBufLength() );
}

