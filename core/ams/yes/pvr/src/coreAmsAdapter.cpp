#include <string.h>
#include <amsportinglayer/inc/System.h>
#include <framework/inc/amsEvents.h>
#include <framework/inc/outBuffer.h>
#include "coreAmsAdapter.h"
#include "amsdebug.h"
#include "amsQueue.h"

void  CoreEventState::STREAM_STATUS_Event(EventFilter*, char* ){
	AMS_Debug(("AMS: Core Adapter ignoring STREAM_STATUS_Event\n"));
}
void  CoreEventState::XCONNECTIO_NEW_STATUS_Event(EventFilter*, char*){}
/******************************************************
*
******************************************************/
void  CoreEventState::APP_START_Event(EventFilter *context, char* payload)
{
	long appId;
	long provId;

	AMS_PL_INTERACTIVE_APP_LOADED *pl = (AMS_PL_INTERACTIVE_APP_LOADED *) (payload);
	appId  = pl->application_id;
	provId = pl->provider_id;
	context->BuildEventAppStart(appId, provId);
	
}

/******************************************************
*
******************************************************/
void  CoreEventState::APP_EXIT_Event(EventFilter *context, char* payload)
{
	long appId;
	long provId;

	AMS_PL_INTERACTIVE_APP_LOADED *pl = (AMS_PL_INTERACTIVE_APP_LOADED *) (payload);
	appId  = pl->application_id;
	provId = pl->provider_id;
	context->BuildEventAppExit(appId, provId);
}

/******************************************************
*
******************************************************/
void  CoreEventState::APP_DATA_Event(EventFilter *context, char* payload)
{
	long appId;
	long provId;

	AMS_PL_INTERACTIVE_APP_PRIVATE_DATA *pl = (AMS_PL_INTERACTIVE_APP_PRIVATE_DATA *) (payload);
    appId   = pl->application_id;
	provId  = pl->provider_id;
	
	context->BuildEventAppData(appId, provId, pl->data);
}

/******************************************************
*
******************************************************/
void  CoreEventState::STANDBY_STATUS_Event(EventFilter *context, char* payload)
{
	char standby_mode;

	AMS_PL_OPERATING_MODE *pl = (AMS_PL_OPERATING_MODE *) (payload);
	standby_mode = (char)pl->standby_mode;
	context->BuildEventStandby(standby_mode);
}

/******************************************************
*
******************************************************/
void CoreEventState::SERVICE_STATUS_Event(EventFilter *, char* payload)
{
	AMS_PL_SERVICE_STATUS *pl = (AMS_PL_SERVICE_STATUS*)(payload);
	unsigned short length = 0;

	unsigned char buf[12]; 
	OutBufferBe b(buf);
	
	if (pl->status == AMS_SS_NO_SIGNAL_LOCK){
		AMS_Debug(("AMS: Signal loss on service %02x transponder %02x tuner %02x\n", pl->service_ref.service_id, pl->service_ref.transport_stream_id, pl->tuner_id));
        b << (char)SIGNAL_LOSS 
          << pl->tuner_id
		  << pl->service_ref.original_network_id 
		  << pl->service_ref.transport_stream_id
		  << pl->service_ref.service_id;
        
		length = 12;
	}

	if(pl->status == AMS_SS_SERVICE_RUNNING || pl->status == AMS_SS_NO_SERVICE_SELECTED||
		pl->status == AMS_SS_AWAITING_SERVICE_INFORMATION ||	pl->status == AMS_SS_SERVICE_UNAVAILABLE){
			
			AMS_Debug(("AMS: Service Running on service %02x, tuner %02x\n", pl->service_ref.service_id, pl->tuner_id));
		
			b << (char)SIGNAL_LOCK << pl->tuner_id;
			length = 5;
	}

	if (length)
			AmsQueue::GetInstance()->PostPayload(buf,length);
}

/******************************************************
*
******************************************************/
void  CoreInitState::XCONNECTIO_NEW_STATUS_Event(EventFilter *context, char* payload)
{
	AMS_PL_XCONNECTION_NEW_STATUS *pl = (AMS_PL_XCONNECTION_NEW_STATUS*)(payload);

	if(pl->xconn_type == AMS_XCONNTYPE_LIVE_VIEWING)
	{
		if(pl->xconn_status == AMS_XCONNSTATUS_CREATED)
		{
			context->currentState_ = &context->suspectedLiveState_;
			context->xconnection_ = pl->xconnection;
			context->BuildEventInitSystem();
		}
	}
	else
	{
		if(pl->xconn_type == AMS_XCONNTYPE_PLAYBACK)
		{
			if(pl->xconn_status == AMS_XCONNSTATUS_CREATED)
			{
				context->currentState_ = &context->playbackState_;
				context->xconnection_ = pl->xconnection;
				context->BuildEventInitSystem();
			}
		}
	}

}

/******************************************************
*
******************************************************/
void  CoreSuspectedLiveState::XCONNECTIO_NEW_STATUS_Event(EventFilter *context, char* payload)
{
	AMS_PL_XCONNECTION_NEW_STATUS *pl = (AMS_PL_XCONNECTION_NEW_STATUS*)(payload);
	if(pl->xconnection != context->xconnection_) return;    

	if(pl->xconn_type == AMS_XCONNTYPE_LIVE_VIEWING)
	{
		if(pl->xconn_status == AMS_XCONNSTATUS_DESTROYED)
		{          
			context->currentState_ = &context->liveDeadState_;
		}
	}
}

/******************************************************
*
******************************************************/
void  CoreSuspectedLiveState::SERVICE_STATUS_Event(EventFilter *context, char *payload)
{
	CoreEventState::SERVICE_STATUS_Event(context,payload);

	AMS_PL_SERVICE_STATUS *pl = (AMS_PL_SERVICE_STATUS*)(payload);
	if(pl->xconnection != context->xconnection_) return;

	if(pl->status == AMS_SS_SERVICE_RUNNING)
	{
		//context->serviceId_ = pl->service_ref.service_id;
		context->BuildEventProgram(PROGRAM_OPEN, pl->service_ref.original_network_id, pl->service_ref.transport_stream_id, pl->service_ref.service_id);
		context->currentState_ = &context->liveState_;
	}
}

/******************************************************
*
******************************************************/
void  CoreSuspectedLiveState::STREAM_STATUS_Event(EventFilter *, char *)
{
  // N/A
}

/******************************************************
*
******************************************************/
void  CoreLiveState::XCONNECTIO_NEW_STATUS_Event(EventFilter *context, char* payload)
{
	AMS_PL_XCONNECTION_NEW_STATUS *pl = (AMS_PL_XCONNECTION_NEW_STATUS*)(payload);
	if(pl->xconnection != context->xconnection_) return;    

	if(pl->xconn_type == AMS_XCONNTYPE_LIVE_VIEWING)
	{
		if(pl->xconn_status == AMS_XCONNSTATUS_DESTROYED)
		{     
			context->BuildEventProgram(PROGRAM_OFF,0,0,0);
			context->currentState_ = &context->liveDeadState_;
		}
	}
}

/******************************************************
*
******************************************************/
void  CoreLiveState::SERVICE_STATUS_Event(EventFilter *context, char *payload)
{
	CoreEventState::SERVICE_STATUS_Event(context,payload);
    
	AMS_PL_SERVICE_STATUS *pl = (AMS_PL_SERVICE_STATUS*)(payload);
	if(pl->xconnection != context->xconnection_) return;

	if(pl->status == AMS_SS_SERVICE_RUNNING)
	{
		context->serviceId_ = pl->service_ref.service_id;
		context->BuildEventProgram(PROGRAM_OPEN, pl->service_ref.original_network_id, pl->service_ref.transport_stream_id, pl->service_ref.service_id);
		context->currentState_ = &context->liveState_;
	}
}

/******************************************************
*
******************************************************/
void  CoreLiveState::STREAM_STATUS_Event(EventFilter *context, char *payload)
{
	AMS_PL_STREAM_STATUS *pl = (AMS_PL_STREAM_STATUS*)(payload);
	if(pl->xconnection != context->xconnection_) return;
	if(pl->component_status == AMS_CS_RUNNING)
	{
		context->BuildEventStreamOpen(pl->component_type, pl->es_pid);
	}
	else
		if(pl->component_status == AMS_CS_NOT_RUNNING)
		{
			context->BuildEventStreamClose(pl->component_type);
		}
}

/******************************************************
*
******************************************************/
void  CorePlaybackState::XCONNECTIO_NEW_STATUS_Event(EventFilter *context, char* payload)
{
	AMS_PL_XCONNECTION_NEW_STATUS *pl = (AMS_PL_XCONNECTION_NEW_STATUS*)(payload);
	if(pl->xconnection != context->xconnection_) return;    

	if(pl->xconn_type == AMS_XCONNTYPE_PLAYBACK)
	{
		if(pl->xconn_status == AMS_XCONNSTATUS_DESTROYED)
		{      
		  context->currentState_ = &context->playDeadState_;
		}
	}
}

/******************************************************
*
******************************************************/
void  CorePlaybackState::STREAM_STATUS_Event(EventFilter *, char* )
{
// N/A - Streams are not reported during playback.
}

/******************************************************
*
******************************************************/
void  CoreLiveDeadState::XCONNECTIO_NEW_STATUS_Event(EventFilter *context, char* payload)
{
	AMS_PL_XCONNECTION_NEW_STATUS *pl = (AMS_PL_XCONNECTION_NEW_STATUS*)(payload);

	if(pl->xconn_type == AMS_XCONNTYPE_LIVE_VIEWING)
	{
		if(pl->xconn_status == AMS_XCONNSTATUS_CREATED)
		{
			context->currentState_ = &context->suspectedLiveState_;
			context->xconnection_ = pl->xconnection;
		}
	}
	else
	{
		if(pl->xconn_type == AMS_XCONNTYPE_PLAYBACK)
		{
			context->BuildEventProgram(LIVE_OFF,0,0,0);

			if(pl->xconn_status == AMS_XCONNSTATUS_CREATED)
			{
				context->currentState_ = &context->playbackState_;
				context->xconnection_ = pl->xconnection;
			}
		}
	}
}

/******************************************************
*
******************************************************/
void  CorePlayDeadState::XCONNECTIO_NEW_STATUS_Event(EventFilter *context, char* payload)
{
	AMS_PL_XCONNECTION_NEW_STATUS *pl = (AMS_PL_XCONNECTION_NEW_STATUS*)(payload);

	if(pl->xconn_type == AMS_XCONNTYPE_LIVE_VIEWING)
	{
		context->BuildEventProgram(PLAY_OFF, 0,0,0);
		if(pl->xconn_status == AMS_XCONNSTATUS_CREATED)
		{
			context->currentState_ = &context->suspectedLiveState_;
			context->xconnection_ = pl->xconnection;
		}
	}
	else
	{
		if(pl->xconn_type == AMS_XCONNTYPE_PLAYBACK)
		{
			if(pl->xconn_status == AMS_XCONNSTATUS_CREATED)
			{
				context->currentState_ = &context->playbackState_;
				context->xconnection_ = pl->xconnection;
				context->BuildEventProgram(PLAY_OPEN_IMMEDIATE, 0,0,0);
			}
		}
	}
}

/******************************************************
*
******************************************************/
bool  EventFilter::SetEvent(ULONG eventId, char* payload, USHORT plSize)
{
	//extern void print_event_payload(ULONG event, char *payload);
	sspEventLength_ = 0;

	PrintState(currentState_);

	switch(eventId)
	{
	case AMS_EV_XCONNECTION_NEW_STATUS:
		{
			currentState_->XCONNECTIO_NEW_STATUS_Event(this, payload);
		}
		break;

	case AMS_EV_SERVICE_STATUS:
		{
			currentState_->SERVICE_STATUS_Event(this, payload);
		}
		break;

	case AMS_EV_STREAM_STATUS:
		{
			currentState_->STREAM_STATUS_Event(this, payload);
		}
		break;
   
	case AMS_EV_STANDBY_STATUS:
		{
			currentState_->STANDBY_STATUS_Event(this, payload);
		}
		break;
	case  AMS_EV_APP_LOADED:
		{
			currentState_->APP_START_Event(this, payload);
		}
		break;
	case AMS_EV_APP_UNLOADED:
		{
			currentState_->APP_EXIT_Event(this, payload);
		}
		break;
	case AMS_EV_APP_PRIVATE_DATA:
		{
			currentState_->APP_DATA_Event(this, payload);
		}
		break;
	case AMS_EV_OFFSET:
		{
			AMS_Memcpy(sspEvent_,payload, MAX_AMS_DESC_SIZE);
			sspEventLength_ = MAX_AMS_DESC_SIZE;
		}
		break;
	default:
		break;
	}
#ifdef AMS_DEBUG
    //print_event_payload(eventId, payload);
#endif

	return 0;
}

/******************************************************
*
******************************************************/
void  EventFilter::BuildEventProgram(char const eventType,unsigned short const networkId, unsigned char const transponderId, unsigned long const serviceId)
{
	memset(sspEvent_, 0, MAX_AMS_DESC_SIZE);

	OutBufferBe b((unsigned char *)sspEvent_);

	b   << eventType
		<< networkId
		<< transponderId
		<< serviceId;
	
	AMS_Debug(("AMS: eventType = %d, buffer = %d\n",eventType, sspEvent_[1]));
	sspEventLength_ = 8;
}

/******************************************************
*
******************************************************/
void  EventFilter::BuildEventStreamOpen(char const streamTag, short const streamId)
{
	memset(sspEvent_, 0, MAX_AMS_DESC_SIZE);
	sspEvent_[0] = (char)STREAM_OPEN;
	if (streamTag == AMS_CT_VIDEO)
		sspEvent_[1] = 'V';  
	else if (streamTag == AMS_CT_AUDIO)
		sspEvent_[1] = 'A';  
	else if (streamTag == AMS_CT_DSMCC)
		sspEvent_[1] = 'D';  
	PutChar(streamId, (unsigned char*)(&sspEvent_[2]) );
	sspEventLength_ = 4;
}

/******************************************************
*
******************************************************/
void  EventFilter::BuildEventStreamClose(char const streamTag)
{
	memset(sspEvent_, 0, MAX_AMS_DESC_SIZE);
	sspEvent_[0] = (char)STREAM_CLOSE;
	if (streamTag == AMS_CT_VIDEO)
		sspEvent_[1] = 'V';  
	else if (streamTag == AMS_CT_AUDIO)
		sspEvent_[1] = 'A';  
	else if (streamTag == AMS_CT_DSMCC)
		sspEvent_[1] = 'D';  
	sspEventLength_ = 2;
}

/******************************************************
*
******************************************************/
void  EventFilter::BuildEventAppStart(long const applicationId, long const providerId)
{
	memset(sspEvent_, 0, MAX_AMS_DESC_SIZE);
	sspEvent_[0] = (char)APP_START;
	PutChar(applicationId, (unsigned char*)(&sspEvent_[1]));
	PutChar(providerId, (unsigned char*)(&sspEvent_[5]));
	sspEventLength_ = 9;
}

/******************************************************
*
******************************************************/
void  EventFilter::BuildEventAppData(long const applicationId, long const providerId, AMS_UCHAR *data)
{
	memset(sspEvent_, 0, MAX_AMS_DESC_SIZE);
	sspEvent_[0] = (char)APP_DATA;
	PutChar(applicationId, (unsigned char*)(&sspEvent_[1]));
	PutChar(providerId, (unsigned char*)(&sspEvent_[5]));
	memcpy(&sspEvent_[9], data, 16);
	sspEventLength_ = 25;
}

/******************************************************
*
******************************************************/
void  EventFilter::BuildEventAppExit(long const applicationId, long const providerId)
{
	memset(sspEvent_, 0, MAX_AMS_DESC_SIZE);
	sspEvent_[0] = (char)APP_END;
	PutChar(applicationId, (unsigned char*)(&sspEvent_[1]));
	PutChar(providerId, (unsigned char*)(&sspEvent_[5]));
	sspEventLength_ = 9;
}

/******************************************************
*
******************************************************/
void  EventFilter::BuildEventStandby(char const type)
{
	memset(sspEvent_, 0, MAX_AMS_DESC_SIZE);

	if (type == 1)	sspEvent_[0] = (char)STANDBY_IN;
	else 
		if (type == 0)  sspEvent_[0] = (char)STANDBY_OUT;
		else return;
	
	sspEvent_[1] = type;
	sspEventLength_ = 2;
}

/******************************************************
*
******************************************************/
void EventFilter::BuildEventInitSystem()
{
	memset(sspEvent_, 0, MAX_AMS_DESC_SIZE);
	sspEvent_[0] = (char)INIT_CONFIGURATION;
	sspEventLength_ = 1;
	AmsQueue::GetInstance()->PostPayload((unsigned char*)sspEvent_,sspEventLength_);

	memset(sspEvent_, 0, MAX_AMS_DESC_SIZE);
	sspEvent_[0] = (char)INIT_SYSTEM; 
	sspEventLength_ = 1;
	AmsQueue::GetInstance()->PostPayload((unsigned char*)sspEvent_,sspEventLength_);
}

/******************************************************
*
******************************************************/
void  EventFilter::PrintEvent()
{
	AMS_Debug(("[AMS]EventFilter::PrintEvent: "));
	for(int i = 0; i < sspEventLength_; i++)
	{
		AMS_Debug(("%02X", sspEvent_[i]));
	}
	AMS_Debug(("\n"));
}

/******************************************************
*
******************************************************/
void EventFilter::PrintState(CoreEventState *state)
{
	if(state == &liveState_)				AMS_Debug(("[AMS]State: CoreLiveState\n"));
	else if(state == &playbackState_)       AMS_Debug(("[AMS]State: CorePlaybackState\n"));
	else if(state == &liveDeadState_)       AMS_Debug(("[AMS]State: CoreLiveDeadState\n"));
	else if(state == &playDeadState_)       AMS_Debug(("[AMS]State: CorePlayDeadState\n"));
	else if(state == &suspectedLiveState_)  AMS_Debug(("[AMS]State: CoreSuspectedLiveState\n"));
	else if(state == &initState_ )			AMS_Debug(("[AMS]State: CoreInitState\n" ));
	else 									AMS_Debug(("[AMS]State: Unknown\n"));
}

