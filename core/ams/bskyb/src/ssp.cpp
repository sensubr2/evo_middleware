#include <framework/inc/outBuffer.h>
#include <framework/inc/amsEvents.h>
#include <framework/inc/PscAdapter.h>
#include <framework/inc/PscClient.h>
#include <live/inc/liveEP.h>
#include <live/bskyb/inc/ProgCompactor.h>
#include <play/inc/playEP.h>
//#include <Play/playCompactor.h>
#include <play/inc/PlayAdapter.h>
//#include <iAPP/iAppCompactor.h>
#include <config/inc/config.h>
#include <config/inc/configEP.h>
#include <ssfmngr/inc/headersCompactor.h>
#include <ssfmngr/inc/ssfMngrEP.h>
#include "amsDebug.h"
#include "amsQueue.h"
#include <framework/inc/utils.h>
#include "ssp.h"

typedef enum{
	INIT_STATE       = 0,
	READY_FOR_EVENTS = 1 
}SysState;


#define VERSION_STR "1.avram" //for compiling - delete this line. TODO
#define PLATFORM_STR "2.avram" //for compiling - delete this line. TODO

#ifdef DEBUG
char *_what_string = "@(#)" "SSP Engine "__DATE__", "__TIME__" , version " VERSION_STR " " PLATFORM_STR " debug secure";
#else
char *_what_string = "@(#)" "SSP Engine "__DATE__", "__TIME__" , version " VERSION_STR " " PLATFORM_STR " release secure";
#endif


/***********************************************************
*AMS 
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
	{APP_START,EP_LIVE}, //avram
	{CALLBACK_TIMER,EP_SSFMNGR},
	{FS_UPDATE,EP_SSFMNGR},
	{INIT_SYSTEM,EP_SSFMNGR},
	{RESTART_TIMER,EP_SSFMNGR},
	{IMMEDIATE_CALLBACK, EP_SSFMNGR},
	{INIT_CONFIGURATION,EP_CONFIG},
	{NP_PARAM,EP_CONFIG},
	{LAST_EVENT,EP_LAST}
};

typedef enum {
	o_program_open = 1,
	o_stream_open,
	o_stream_close,
	o_video_status,
	o_stand_by,
	o_program_close,
	o_application,
	o_private_data
}descriptorTag;
static EventProcessor *EpList_[EP_LAST];

/***********************************************************
*
***********************************************************/
// AmsEvent getEventType(unsigned long pipeTag, int cond, int arg1)
// {
// 	AmsEvent ev = NO_AMS_EVENT;
// 
// 	switch(cond){
// 		case o_program_open:
// 			if((pipeTag == AmsQueue::GetInstance()->GetPipeTag("t1_display")) || (pipeTag == AmsQueue::GetInstance()->GetPipeTag("t2_display"))){
// 				ev = PROGRAM_OPEN; 
// 				PostDescriptor(PLAY_OFF);
// 			}
// 			else if (pipeTag == AmsQueue::GetInstance()->GetPipeTag("playback_display")){
// 				ev = PLAY_OPEN_IMMEDIATE;
// 				PostDescriptor(LIVE_OFF);
// 			}
// 			break;
// 		case 4:
// 			ev = STREAM_CLOSE ;
// 			break;
// 		case 5:
// 			ev = STREAM_OPEN; 
// 			break;
// 		case 7:
// 			if (arg1 == 1)
// 				ev = STANDBY_IN; 
// 			if (arg1 == 0)
// 				ev = STANDBY_OUT;
// 			break;
// 		case 20:
// 			ev = APP_START;
// 			break;
// 		default: break;
// 	}
// 
// 	return ev;
// }

/***********************************************************
*
***********************************************************/
void ProcessEvent(char* payload)
{
	AmsEvent ev = (AmsEvent)payload[0];

	AMS_Debug(("AMS : In process event. event = %d\n", ev));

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
	PscClient::GetInstance()->Init();
	PlayAdapter    playAdapter;
	LiveEP         liveEp;
	PlayEP         playEp; 
	ConfigEP       configEp;
	SsfMngrEP      ssfEp;
	//EventProcessor iApp;

	EpList_[EP_LIVE]    = &liveEp;
	EpList_[EP_CONFIG]  = &configEp;
	EpList_[EP_SSFMNGR] = &ssfEp;
	//EpList_[EP_APP]     = &iApp;
	EpList_[EP_PLAY]    = &playEp;

	HeaderCompactor	headerComp (&ssfEp);
	ProgCompactor	ProgComp		(&liveEp);
	playEp.AddCompactor(&ProgComp);
	
	char payload[MAX_AMS_DESC_SIZE];

	while(1) {
		AmsQueue::GetInstance()->PendPayload(payload); 
		ProcessEvent(payload);
	}
}

/******************************************************
* 
******************************************************/
SSPStatus SSP_Init(unsigned char priority)
{
	if(AmsQueue::GetInstance()->CreateTask(AMSMain, priority) == 0)
	{
		return SSP_FAILURE;
	}

	AMS_Debug(("AMS::AMS init Failed\n"));
	return SSP_SUCCEED;  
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
SSPStatus SSP_Event(unsigned char source, short length, const char * descriptor)
{
	unsigned char payload[MAX_AMS_DESC_SIZE];
	OutBufferBe b(payload);

	static SysState state = INIT_STATE;

	if (AmsTimer::GetCurrTime() < 1170000000){  
		state = INIT_STATE;
		AMS_Debug(("AMS : Time still not init\n"));
		return SSP_NOT_INITIALIZED; /* waiting to the Timer start if value < 2007 return */
	}

	if (state == INIT_STATE){
		state = READY_FOR_EVENTS;
		PostDescriptor(INIT_CONFIGURATION);
		PostDescriptor(INIT_SYSTEM);
	}

	unsigned char ev = *((unsigned char *) descriptor) & 0xff;
	unsigned long pipeTag = SetLong(descriptor+2);

	
	switch( ev ){
		case o_program_open:
			if((pipeTag == AmsQueue::GetInstance()->GetPipeTag("t1_display")) || (pipeTag == AmsQueue::GetInstance()->GetPipeTag("t2_display"))){
				//PostDescriptor(PLAY_OFF);  if we get pipe tag in close we wont need this- avram
				b << (unsigned char)PROGRAM_OPEN
					<< SetShort(descriptor+10)
					<< SetShort(descriptor+8);


			}
			else if (pipeTag == AmsQueue::GetInstance()->GetPipeTag("playback_display")){
				//PostDescriptor(LIVE_OFF);  if we get pipe tag in close we wont need this- avram
				b<< (unsigned char)PLAY_OPEN_IMMEDIATE;
				
			}
			break;
		case o_stream_open:
			b<<(unsigned char)STREAM_OPEN	<<(long) (0xFFFFFFFF & *(descriptor+7))	<< SetLong (descriptor+8);
			break;
		case o_stream_close:
			b<<(unsigned char)STREAM_OPEN	<<(long)(0xFFFFFFFF & *(descriptor+7))	;
			break;
		case o_video_status:
			b<<(unsigned char)VIDEO_STATUS  << descriptor[6];
			break;
		case o_stand_by:
			if (descriptor[6]==1)
				b<<(unsigned char)STANDBY_IN;
			else
				b<<(unsigned char)STANDBY_IN;
			break;
		case o_program_close:
			if((pipeTag == AmsQueue::GetInstance()->GetPipeTag("t1_display")) || (pipeTag == AmsQueue::GetInstance()->GetPipeTag("t2_display"))){
				b << (unsigned char)LIVE_OFF;
			}
			else if (pipeTag == AmsQueue::GetInstance()->GetPipeTag("playback_display")){
				b<< (unsigned char)PLAY_OFF;
			}

			break;
		case o_application:
			b<<(unsigned char)APP_START<< SetLong(descriptor+10) << SetLong(descriptor+6);
			break;
		default:
			break;
	}


 	AMS_Debug(("AMS: t1_display = %d , t2_display = %d\n",o_pipe_get_tag("t1_display"), o_pipe_get_tag("t2_display")));
 	

	AmsQueue::GetInstance()->PostPayload(payload , b.GetBufLength());
	return SSP_SUCCEED;
}

char *SSP_GetVersion()
{
	return _what_string;
}
//void AMS_PutInQueue(unsigned long pipeTag, int cond, int arg1, int arg2)
//{
//	unsigned char payload[MAX_AMS_DESC_SIZE];
//	OutBufferBe b(payload);
//
//	static SysState state = INIT_STATE;
//
//	if (AmsTimer::GetCurrTime() < 1170000000){  
//		state = INIT_STATE;
//		AMS_Debug(("AMS : Time still not init\n"));
//		return; /* waiting to the Timer start if value < 2007 return */
//	}
//
//	if (state == INIT_STATE){
//		state = READY_FOR_EVENTS;
//		PostDescriptor(INIT_CONFIGURATION);
//		PostDescriptor(INIT_SYSTEM);
//	}
//
//	AmsEvent ev = getEventType(pipeTag, cond, arg1);
//	if (ev == NO_AMS_EVENT)
//		return;
//
//	if (ev == PROGRAM_OPEN) PostDescriptor(PLAY_OFF);
//	if (ev == PLAY_OPEN_IMMEDIATE)    PostDescriptor(LIVE_OFF);
//
//	b << (unsigned char)ev
//		<< long(arg1)
//		<< long(arg2);
//
//
//	AMS_Debug(("AMS: t1_display = %d , t2_display = %d\n",o_pipe_get_tag("t1_display"), o_pipe_get_tag("t2_display")));
//	AMS_Debug(("AMS: Get Event %d pipe tag = %d arg 1 = %d arg 2 = %d\n", cond, pipeTag ,arg1, arg2));
//
//	AmsQueue::GetInstance()->PostPayload(payload , b.GetBufLength());
//}
