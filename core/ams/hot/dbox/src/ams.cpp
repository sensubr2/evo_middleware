#include <framework/inc/outBuffer.h>
#include <framework/inc/amsEvents.h>
#include <live/inc/liveEP.h>
#include <live/inc/liveCompactor.h>
#include <iapp/inc/iAppCompactor.h>
#include <config/inc/config.h>
#include <config/inc/configEP.h>
#include <ssfmngr/inc/headersCompactor.h>
#include <ssfmngr/inc/ssfMngrEP.h>
#include "amsDebug.h"
#include "amsQueue.h"
#include "ams.h"

typedef enum{
	INIT_STATE       = 0,
	READY_FOR_EVENTS = 1 
}SysState;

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
unsigned char getEventType(int cond, int arg1)
{
	AmsEvent ev = NO_AMS_EVENT;

	switch(cond){
		case 1:
		  ev = PROGRAM_OPEN; 
		  break;
		case 4:
			ev = STREAM_CLOSE ;
		  break;
		case 5:
			ev = STREAM_OPEN; 
			break;
		case 7:
			if (arg1 == 1)
				ev = STANDBY_IN; 
			if (arg1 == 0)
				ev = STANDBY_OUT;
			break;
		case 20:
			ev = APP_START;
			break;
		default: break;
	}

	return (unsigned char)ev;
}

/***********************************************************
*
***********************************************************/
void ProcessEvent(char* payload)
{
	AmsEvent ev = (AmsEvent)payload[0];

	for(int i=0; i< LAST_EVENT ; i++)
	{
		if(eventMap_[i].eventId_ == LAST_EVENT)
			return;

		if( ev == eventMap_[i].eventId_){
			EpList_[eventMap_[i].ep_]->ProcessEvent(payload);
			return ;
		}
	}
}

/******************************************************
* 
******************************************************/
void AMSMain(void *)
{
  	LiveEP         liveEp;
	ConfigEP       configEp;
	SsfMngrEP      ssfEp;
	EventProcessor iApp;
	
	EpList_[EP_LIVE]    = &liveEp;
	EpList_[EP_CONFIG]  = &configEp;
	EpList_[EP_SSFMNGR] = &ssfEp;
	EpList_[EP_APP]     = &iApp;

	LiveCompactor      liveComp   (&liveEp);
	iAppCompactor      iAppComp   (&iApp); 
	HeaderCompactor    headerComp (&ssfEp);


	char payload[MAX_AMS_DESC_SIZE];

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
	if(AmsQueue::GetInstance()->CreateTask(AMSMain, priority) == 0)
	{
		return 0;
	}
	AMS_Debug(("AMS::AMS init Failed\n"));
    return 1;  
}

/******************************************************
* 
******************************************************/
void PostDescriptor(AmsEvent ev)
{
	unsigned char payload[1] = {ev};

	AmsQueue::GetInstance()->PostPayload(payload , 1);

}

/***********************************************************
*
***********************************************************/
void AMS_ImmediateCallback(long)
{
	AMS_Debug(("AMS: in AMS_ImmediateCallback\n"));

	PostDescriptor(IMMEDIATE_CALLBACK);
}

/******************************************************
* 
******************************************************/
void AMS_PutInQueue(int cond, int arg1, int arg2)
{
	unsigned char payload[MAX_AMS_DESC_SIZE];
	OutBufferBe b(payload);
    
	static SysState state = INIT_STATE;

	if (AmsTimer::GetCurrTime() < 1170000000){  
		state = INIT_STATE;
		AMS_Debug(("AMS : Time still not init\n"));
		return; /* waiting to the Timer start if value < 2007 return */
	}

	if (state == INIT_STATE){
		state = READY_FOR_EVENTS;
		PostDescriptor(INIT_CONFIGURATION);
		PostDescriptor(INIT_SYSTEM);
	}

	b << getEventType(cond, arg1)
      << long(arg1)
	  << long(arg2);

	AMS_Debug(("AMS: Get Event %d, arg_1 = 0x%08X arg_2 = 0x%08X\n", getEventType(cond,arg1),arg1, arg2));

	AmsQueue::GetInstance()->PostPayload(payload , MAX_AMS_DESC_SIZE);
}

