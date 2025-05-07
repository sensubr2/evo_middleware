#include <framework/inc/outBuffer.h>
#include <framework/inc/utils.h>
#include <framework/inc/amsEvents.h>
#include <framework/inc/PscAdapter.h>
#include <framework/inc/PscClient.h>
#include <amsportinglayer/inc/Timer.h>
#include <play/inc/PlayAdapter.h>
#include "barbMngr.h"
#include "amsdebug.h"
#include "amsQueue.h"
#include "ams.h"


/***********************************************************
*AMS for Sky Italy BARB
***********************************************************/
AMS_DEBUG_DEFINE_FILE_INFO("ams.cpp");
AMS_DEBUG_DECLARE;
/***********************************************************
*
***********************************************************/
#ifdef AMS_DEBUG
char* getAmsEventName( AmsEvent ev )
{
	AMS_DEBUG_DEFINE_FUNC_INFO("getAmsEventName(AmsEvent)");
	
	static char name[64];
	unsigned char i;

	i = ( ev < LAST_EVENT ) ? ((unsigned char)ev) : ((unsigned char)LAST_EVENT);
	AMS_Sprintf( name, "%s [0x%02X]", _AmsEventName[i], ev );

	return name;
}
#else
char* getAmsEventName(AmsEvent)
{
	#define name "?????"
	return name;
}
#endif /* AMS_DEBUG */

AmsEvent getEventType(AMS_API_EVENT ams_event, unsigned long pipe_tag)
{
	AMS_DEBUG_DEFINE_FUNC_INFO("getEventType");

	AmsEvent ev = NO_AMS_EVENT;
	unsigned int	i;
	char			buf[16];

	if (ams_event != AMS_API_EVENT_PROGRAM_ON)
		return ev;

	if( pipe_tag == AmsQueue::GetInstance()->GetPipeTag("playback_display") )
	{
		return PLAY_OPEN;
	}

	for( i = 0; i < AMS_MAX_TUNERS; i++ )
	{
		AMS_Sprintf( buf, "t%d_display", i + 1 );
		if( pipe_tag == AmsQueue::GetInstance()->GetPipeTag( buf ) )
		{
			ev = PROGRAM_OPEN;
			break;
		}
	}

	return ev;
}

/***********************************************************
*
***********************************************************/
void ProcessEvent(char* payload)
{
	AMS_DEBUG_DEFINE_FUNC_INFO("ProcessEvent");

	BarbMngr::GetInstance()->ProcessEvent(payload);
}

/******************************************************
* 
******************************************************/
void AMSMain(void *)
{
	AMS_DEBUG_DEFINE_FUNC_INFO("AMSMain");

	PscClient::GetInstance()->Init( AMS_XCLIENT_MSG_GROUPS );
	/* It must be call them constructor for registration.
	This is not local!!! */
	PlayAdapter		playAdapter;
			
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
AMS_API_STATUS AMS_Init(unsigned char priority)
{
	AMS_DEBUG_DEFINE_FUNC_INFO("AMS_Init");
	AMS_DEBUG_INIT;
	AMS_DEBUG_TRACE(("start\n"));
	if(AmsQueue::GetInstance()->CreateTask(AMSMain, priority) == 0)
	{
		AMS_DEBUG_TRACE(("OK\n"));
		return AMS_API_STATUS_OK;
	}
	AMS_DEBUG_ERROR(("Failed\n"));
    return AMS_API_STATUS_FAILURE;  
}

/******************************************************
* 
******************************************************/
void PostDescriptor(AmsEvent ev)
{
	AMS_DEBUG_DEFINE_FUNC_INFO("PostDescriptor");

	unsigned char payload[MIN_AMS_DESC_SIZE] = {ev};

	AmsQueue::GetInstance()->PostPayload(payload , MIN_AMS_DESC_SIZE);
}

/******************************************************
* 
******************************************************/
AMS_API_STATUS AMS_Event(AMS_API_EVENT_SOURCE  event_source,
					     AMS_API_EVENT         ams_event,
					     unsigned char         event_length,
					     unsigned char         *event_payload)
{

	AMS_DEBUG_DEFINE_FUNC_INFO("AMS_Event");

	unsigned char payload[MAX_AMS_DESC_SIZE];
	OutBufferBe b(payload);

	unsigned long pipe_tag    = SetLong((const char*)event_payload);
    unsigned long transponder = SetLong((const char*)(event_payload + 4)); 
	unsigned long service_id  = SetLong((const char*)(event_payload + 8));

	AmsEvent ev = getEventType(ams_event, pipe_tag);

	if (ev == NO_AMS_EVENT)
		AMS_API_STATUS_FAILURE;
	
	if (ev == PROGRAM_OPEN) PostDescriptor(PLAY_OFF);
	if (ev == PLAY_OPEN)    PostDescriptor(LIVE_OFF);


	b << (unsigned char)ev
		<< transponder
		<< service_id;

	AMS_DEBUG_TRACE(("event %s arg_1 = 0x%08X arg_2 = 0x%08X\n",
						getAmsEventName(ev), transponder, service_id));
	AmsQueue::GetInstance()->PostPayload(payload, b.GetBufLength());
	return AMS_API_STATUS_OK;
}

