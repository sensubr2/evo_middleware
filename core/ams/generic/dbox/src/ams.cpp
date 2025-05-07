#include "outBuffer.h"
#include "headersCompactor.h"
#include "amsEvents.h"
#include "liveEP.h"
#include "config.h"
#include "configEP.h"
#include "liveCompactor.h"
#include "iAppCompactor.h"
#include "ssfMngrEP.h"
#include "amsdebug.h"
#include "amsQueue.h"
#include "ams.h"

typedef enum{
	INIT_STATE       = 0,
	READY_FOR_EVENTS = 1 
}SysState;

AMS_DEBUG_DEFINE_FILE_INFO("ams.cpp");
AMS_DEBUG_DECLARE;
/***********************************************************
* AMS for Dbox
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
/*	{APP_END,EP_APP},
	{APP_DATA,EP_APP}, */
	{INIT_SYSTEM,EP_SSFMNGR},
	{INIT_CONFIGURATION,EP_CONFIG},
	{NP_PARAM,EP_CONFIG},
	{PREPARE_FORWARD,EP_SSFMNGR},
	{HEADEND_REQUESTED_SESSION, EP_SSFMNGR},
/* Ghost file. CQ075540: AMS daily callback does not work */
	{CLOSE_SSF_SESSION, EP_SSFMNGR},
	{GHOST_FILE_TIMER, EP_SSFMNGR},
/* END_of Ghost file */
	{LAST_EVENT,EP_LAST}
};


static EventProcessor *EpList_[EP_LAST];

/***********************************************************
*
***********************************************************/
AmsEvent getEventType(int cond, int arg1)
{
	AMS_DEBUG_DEFINE_FUNC_INFO("getEventType");

	AmsEvent ev = NO_AMS_EVENT;

	switch( cond )
	{
	case OTV_PROGRAM_OPEN:
		ev = PROGRAM_OPEN; 
		AMS_DEBUG_TRACE(("AMS: OTV_PROGRAM_OPEN arrived\n"));
		break;
	case OTV_STREAM_CLOSE:
		ev = STREAM_CLOSE;
		AMS_DEBUG_TRACE(("AMS: OTV_STREAM_CLOSE arrived\n"));
		break;
	case OTV_STREAM_OPEN:
		AMS_DEBUG_TRACE(("AMS: OTV_STREAM_OPEN arrived\n"));
		break;
	case CA_STREAM_RUNNING:
		ev = STREAM_OPEN;
		AMS_DEBUG_TRACE(("AMS: CA_STREAM_RUNNING arrived\n"));
		break;
	case CA_STREAM_WAITING:
		AMS_DEBUG_TRACE(("AMS: CA_STREAM_WAITING arrived\n"));
		break;
	case STANDBY_MODE: /* HARDCODED_IN_VERIFIER */
		if (arg1 == 1)
		{
			ev = STANDBY_IN; 
			AMS_DEBUG_TRACE(("AMS: STANDBY_MODE arrived mode IN\n"));
		}
		if (arg1 == 0)
		{
			ev = STANDBY_OUT;
			AMS_DEBUG_TRACE(("AMS: STANDBY_MODE arrived mode OUT\n"));
		}
		break;
	case IAPP_LAUNCH: /* HARDCODED_IN_VERIFIER */
		ev = APP_START;
		AMS_DEBUG_TRACE(("AMS: IAPP_LAUNCH arrived\n"));
		break;
	default: break;
	}

	return ev;
}

/***********************************************************
*
***********************************************************/
void ProcessEvent(char* payload)
{
	AMS_DEBUG_DEFINE_FUNC_INFO("ProcessEvent");

	AmsEvent ev = (AmsEvent)payload[0];
	AMS_DEBUG_TRACE(("%s\n", getAmsEventName(ev)));

	for(int i=0; i< LAST_EVENT ; i++)
	{
		if(eventMap_[i].eventId_ == LAST_EVENT)
		{
			if( ( ev > NO_AMS_EVENT ) && ( ev < LAST_EVENT ) )
			{
				AMS_DEBUG_WARN(("Event %s not in the EventMap!!!\n", getAmsEventName(ev)));
			}
			return;
		}

		if( ev == eventMap_[i].eventId_){
			EpList_[eventMap_[i].ep_]->ProcessEvent(payload);
			return ;
		}
	}
}

/******************************************************
* 
******************************************************/
void AMSMain(void *v)
{
	AMS_DEBUG_DEFINE_FUNC_INFO("AMSMain");

  	LiveEP         liveEp;
	ConfigEP       configEp;
	SsfMngrEP      ssfEp;
	EventProcessor iApp;
	
	EpList_[EP_LIVE]   = &liveEp;
	EpList_[EP_CONFIG] = &configEp;
	EpList_[EP_SSFMNGR] = &ssfEp;
	EpList_[EP_APP]     = &iApp;

	LiveCompactor      liveComp   (&liveEp);
	iAppCompactor      iAppComp   (&iApp); 
	HeaderCompactor    headerComp (&ssfEp);

	char payload[MAX_AMS_DESC_SIZE];

	AMS_DEBUG_TRACE(("start\n"));

	while(1) {
		AmsQueue::GetInstance()->PendPayload(payload); 
		ProcessEvent(payload);
	}
}
 
/******************************************************
* 
******************************************************/
int AMS_Init(unsigned char priority)
{
	AMS_DEBUG_DEFINE_FUNC_INFO("AMS_Init");
	AMS_DEBUG_INIT;
	AMS_DEBUG_TRACE(("start\n"));
	if(AmsQueue::GetInstance()->CreateTask(AMSMain, priority) == 0)
	{
		AMS_DEBUG_TRACE(("OK\n"));
		return 0;
	}
	AMS_DEBUG_ERROR(("Failed\n"));
    return 1;  
}

/******************************************************
* 
******************************************************/
void PostDescriptor(AmsEvent ev)
{
	AMS_DEBUG_DEFINE_FUNC_INFO("PostDescriptor");

	unsigned char payload[1] = {ev};

	AmsQueue::GetInstance()->PostPayload(payload , 1);
}

/***********************************************************
*
***********************************************************/
void AMS_ImmediateCallback(long)
{
	AMS_DEBUG_DEFINE_FUNC_INFO("AMS_ImmediateCallback");

	AMS_DEBUG_TRACE(("start\n"));
	PostDescriptor(IMMEDIATE_CALLBACK);
}

/******************************************************
* 
******************************************************/
void AMS_PutInQueue(int cond, int arg1, int arg2, unsigned long)
{
	AMS_DEBUG_DEFINE_FUNC_INFO("AMS_PutInQueue");

	unsigned char payload[MAX_AMS_DESC_SIZE];
	OutBufferBe b(payload);
	static SysState state = INIT_STATE;

	if (AmsTimer::GetCurrTime() < 0xFFFF){
		state = INIT_STATE;
		return; /* waiting to the Timer start */
	}

	if (state == INIT_STATE){
		state = READY_FOR_EVENTS;
		PostDescriptor(INIT_CONFIGURATION);
		PostDescriptor(INIT_SYSTEM);
	}

	AmsEvent ev = getEventType(cond, arg1);
	b << (unsigned char)ev
      << long(arg1)
	  << long(arg2);

	AMS_DEBUG_TRACE(("event %s arg_1 = 0x%08X arg_2 = 0x%08X\n",
					getAmsEventName(ev), arg1, arg2));

	AmsQueue::GetInstance()->PostPayload(payload, b.GetBufLength());
}
