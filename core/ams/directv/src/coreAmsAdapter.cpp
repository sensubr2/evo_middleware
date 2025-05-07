#include <framework/inc/amsEvents.h>
#include <framework/inc/outBuffer.h>
#include <amsportinglayer/inc/System.h>
#include <string.h>

#include "coreAmsAdapter.h"
#include "amsDebug.h"
#include "amsQueue.h"

AMS_DEBUG_DEFINE_FILE_INFO("coreAmsAdapter.cpp");
/******************************************************
*
******************************************************/
void  CoreEventState::STREAM_STATUS_Event(EventFilter*, char* )
{
	AMS_DEBUG_DEFINE_FUNC_INFO("CoreEventState::STREAM_STATUS_Event");

	AMS_DEBUG_TRACE(("ignore STREAM_STATUS_Event\n"));
}
void  CoreEventState::XCONNECTIO_NEW_STATUS_Event(EventFilter*, char*){}
/******************************************************
*
******************************************************/
void  CoreEventState::APP_START_Event(EventFilter *context, char* payload)
{
	AMS_DEBUG_DEFINE_FUNC_INFO("CoreEventState::APP_START_Event");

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
	AMS_DEBUG_DEFINE_FUNC_INFO("CoreEventState::APP_EXIT_Event");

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
	AMS_DEBUG_DEFINE_FUNC_INFO("CoreEventState::APP_DATA_Event");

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
	AMS_DEBUG_DEFINE_FUNC_INFO("CoreEventState::STANDBY_STATUS_Event");

	char standby_mode;

	AMS_PL_OPERATING_MODE *pl = (AMS_PL_OPERATING_MODE *) (payload);
	standby_mode = (char)pl->standby_mode;
	context->BuildEventStandby(standby_mode);
}

/************************************************************************/
/*                                                                      */
/************************************************************************/
void  CoreEventState::APG_BOOT_Event(EventFilter *context, char *payload)
{
	AMS_DEBUG_DEFINE_FUNC_INFO("CoreEventState::APG_BOOT_Event");

	AMS_PL_APG_EVENT *pl = (AMS_PL_APG_EVENT *) (payload);
	
	AMS_DEBUG_TRACE(("event: %d\n",pl->apg_event));
	context->BuildEventApgBoot(pl->apg_event);
}

/******************************************************
*
******************************************************/
void CoreEventState::SERVICE_STATUS_Event(EventFilter *, char* payload)
{
	AMS_DEBUG_DEFINE_FUNC_INFO("CoreEventState::SERVICE_STATUS_Event");

	AMS_PL_SERVICE_STATUS *pl = (AMS_PL_SERVICE_STATUS*)(payload);
	unsigned char buf[10];
	OutBufferBe b(buf);
	unsigned short length = 0;

    if ((pl->tuner_type == AMS_TUNER_TYPE_SATELLITE_SLAVE)|| 
		(pl->tuner_type == AMS_TUNER_TYPE_UNKNOWN))
		 return;

	if (pl->status == AMS_SS_NO_SIGNAL_LOCK){
		AMS_DEBUG_TRACE(("Signal loss on service 0X%02x transponder 0X%02x tuner_id 0X%02x, tuner type 0X%02x, service status= %d\n",
						pl->service_ref.service_id,
						pl->service_ref.transport_stream_id,
						pl->tuner_id,
						pl->tuner_type,
						pl->status));
        b << (char)SIGNAL_LOSS 
          << pl->tuner_id
		  << pl->service_ref.service_id 
		  << pl->service_ref.transport_stream_id;
        
		length = 10;
	}

	if(pl->status == AMS_SS_SERVICE_RUNNING ||
	   pl->status == AMS_SS_NO_SERVICE_SELECTED ||
       pl->status == AMS_SS_AWAITING_SERVICE_INFORMATION ||
	   pl->status == AMS_SS_SERVICE_UNAVAILABLE)
    {
	
		AMS_DEBUG_TRACE(("Running on service 0X%02x, tuner_id 0X%02x, tuner type 0X%02x, service status= %d\n",
						pl->service_ref.service_id,
						pl->tuner_id,
						pl->tuner_type,
						pl->status));
		
		b << (char)SIGNAL_LOCK
          << pl->tuner_id;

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
	AMS_DEBUG_DEFINE_FUNC_INFO("CoreInitState::XCONNECTIO_NEW_STATUS_Event");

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
	AMS_DEBUG_DEFINE_FUNC_INFO("CoreSuspectedLiveState::XCONNECTIO_NEW_STATUS_Event");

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
	AMS_DEBUG_DEFINE_FUNC_INFO("CoreSuspectedLiveState::SERVICE_STATUS_Event");

	CoreEventState::SERVICE_STATUS_Event(context,payload);

	AMS_PL_SERVICE_STATUS *pl = (AMS_PL_SERVICE_STATUS*)(payload);
	if(pl->xconnection != context->xconnection_) return;

	if(pl->status == AMS_SS_SERVICE_RUNNING)
	{
		context->serviceId_ = pl->service_ref.service_id;
		context->BuildEventProgram(PROGRAM_OPEN, context->serviceId_);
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
	AMS_DEBUG_DEFINE_FUNC_INFO("CoreLiveState::XCONNECTIO_NEW_STATUS_Event");

	AMS_PL_XCONNECTION_NEW_STATUS *pl = (AMS_PL_XCONNECTION_NEW_STATUS*)(payload);
	if(pl->xconnection != context->xconnection_) return;    

	if(pl->xconn_type == AMS_XCONNTYPE_LIVE_VIEWING)
	{
		if(pl->xconn_status == AMS_XCONNSTATUS_DESTROYED)
		{     
			context->BuildEventProgram(PROGRAM_OFF, context->serviceId_);
			context->currentState_ = &context->liveDeadState_;
		}
	}
}

/******************************************************
*
******************************************************/
void  CoreLiveState::SERVICE_STATUS_Event(EventFilter *context, char *payload)
{
	AMS_DEBUG_DEFINE_FUNC_INFO("CoreLiveState::SERVICE_STATUS_Event");

	CoreEventState::SERVICE_STATUS_Event(context,payload);
    
	AMS_PL_SERVICE_STATUS *pl = (AMS_PL_SERVICE_STATUS*)(payload);
	if(pl->xconnection != context->xconnection_) 
		return;

	if(pl->status == AMS_SS_SERVICE_RUNNING)
	{
		context->serviceId_ = pl->service_ref.service_id;
		context->BuildEventProgram(PROGRAM_OPEN, context->serviceId_);
		context->currentState_ = &context->liveState_;
	}
}

/******************************************************
*
******************************************************/
void  CoreLiveState::STREAM_STATUS_Event(EventFilter *context, char *payload)
{
	AMS_DEBUG_DEFINE_FUNC_INFO("CoreLiveState::STREAM_STATUS_Event");

	AMS_PL_STREAM_STATUS *pl = (AMS_PL_STREAM_STATUS*)(payload);
	if(pl->xconnection != context->xconnection_) return;
	if(pl->component_status == AMS_CS_RUNNING)
	{
		context->BuildEventStreamOpen(pl->component_type, pl->scid);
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
	AMS_DEBUG_DEFINE_FUNC_INFO("CorePlaybackState::XCONNECTIO_NEW_STATUS_Event");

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
	AMS_DEBUG_DEFINE_FUNC_INFO("CoreLiveDeadState::XCONNECTIO_NEW_STATUS_Event");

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
			context->BuildEventProgram(LIVE_OFF, context->serviceId_);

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
	AMS_DEBUG_DEFINE_FUNC_INFO("CorePlayDeadState::XCONNECTIO_NEW_STATUS_Event");

	AMS_PL_XCONNECTION_NEW_STATUS *pl = (AMS_PL_XCONNECTION_NEW_STATUS*)(payload);

	if(pl->xconn_type == AMS_XCONNTYPE_LIVE_VIEWING)
	{
		context->BuildEventProgram(PLAY_OFF, 0);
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
				context->BuildEventProgram(PLAY_OPEN, 0);
			}
		}
	}
}

/******************************************************
*
******************************************************/
bool  EventFilter::SetEvent(ULONG eventId, char* payload, USHORT )
{
	AMS_DEBUG_DEFINE_FUNC_INFO("EventFilter::SetEvent");

	//extern void print_event_payload(ULONG event, char *payload);
	sspEventLength_ = 0;

	AMS_DEBUG_TRACE(("Start \n"));
	AMS_DEBUG_TRACE(("eventId : %d\n", eventId));

	PrintState(currentState_);

	switch(eventId)
	{
	case AMS_EV_XCONNECTION_NEW_STATUS:
		{
			currentState_->XCONNECTIO_NEW_STATUS_Event(this, payload);
			AMS_DEBUG_TRACE(("AMS_EV_XCONNECTION_NEW_STATUS: payload %d \n", payload[0]));

		}
		break;

	case AMS_EV_SERVICE_STATUS:
		{
			currentState_->SERVICE_STATUS_Event(this, payload);
			AMS_DEBUG_TRACE(("AMS_EV_SERVICE_STATUS: payload %d \n", payload[0]));
		}
		break;

	case AMS_EV_STREAM_STATUS:
		{
			currentState_->STREAM_STATUS_Event(this, payload);
			AMS_DEBUG_TRACE(("AMS_EV_STREAM_STATUS: payload %d \n", payload[0]));
		}
		break;
   
	case AMS_EV_STANDBY_STATUS:
		{
			currentState_->STANDBY_STATUS_Event(this, payload);
			AMS_DEBUG_TRACE(("AMS_EV_STANDBY_STATUS: payload %d \n", payload[0]));
		}
		break;
	case  AMS_EV_APP_LOADED:
		{
			currentState_->APP_START_Event(this, payload);
			AMS_DEBUG_TRACE(("AMS_EV_APP_LOADED: payload %d \n", payload[0]));
		}
		break;
	case AMS_EV_APP_UNLOADED:
		{
			currentState_->APP_EXIT_Event(this, payload);
			AMS_DEBUG_TRACE(("AMS_EV_APP_UNLOADED: payload %d \n", payload[0]));
		}
		break;
	case AMS_EV_APP_PRIVATE_DATA:
		{
			currentState_->APP_DATA_Event(this, payload);
			AMS_DEBUG_TRACE(("AMS_EV_APP_PRIVATE_DATA: payload %d \n", payload[0]));
		}
		break;
	case AMS_EV_OFFSET:
		{
			AMS_Memcpy(sspEvent_,payload, MAX_AMS_DESC_SIZE);
			sspEventLength_ = MAX_AMS_DESC_SIZE;
			AMS_DEBUG_TRACE(("payload 0x%02X \n", payload[0]));
			AMS_DEBUG_TRACE(("AMS_EV_OFFSET: payload %d \n", payload[0]));
		}
		break;
	case AMS_EV_APG_EVENT:
		{
			currentState_->APG_BOOT_Event(this, payload);			
			AMS_DEBUG_TRACE(("AMS_EV_APG_EVENT: payload %d \n", payload[0]));
		}
		break;
	default:
			AMS_DEBUG_TRACE(("default: payload 0x%02X \n", payload[0]));
			AMS_DEBUG_TRACE(("default: eventId : %d\n", eventId));
		break;
	}

	if (sspEventLength_ != 0){
		PrintState(currentState_);
	    PrintEvent();
	}

	return 0;
}

/******************************************************
*
******************************************************/
void  EventFilter::BuildEventProgram(char const eventType, long const channelObjectId)
{
	AMS_DEBUG_DEFINE_FUNC_INFO("EventFilter::BuildEventProgram");

	memset(sspEvent_, 0, MAX_AMS_DESC_SIZE);
	sspEvent_[0] = eventType;
	PutChar(channelObjectId, (unsigned char*)(&sspEvent_[1]) );
	sspEventLength_ = 5;
}

/******************************************************
*
******************************************************/
void  EventFilter::BuildEventStreamOpen(char const streamTag, short const streamId)
{
	AMS_DEBUG_DEFINE_FUNC_INFO("EventFilter::BuildEventStreamOpen");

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
	AMS_DEBUG_DEFINE_FUNC_INFO("EventFilter::BuildEventStreamClose");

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
	AMS_DEBUG_DEFINE_FUNC_INFO("EventFilter::BuildEventAppStart");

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
	AMS_DEBUG_DEFINE_FUNC_INFO("EventFilter::BuildEventAppData");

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
	AMS_DEBUG_DEFINE_FUNC_INFO("EventFilter::BuildEventAppExit");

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
	AMS_DEBUG_DEFINE_FUNC_INFO("EventFilter::BuildEventStandby");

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
	AMS_DEBUG_DEFINE_FUNC_INFO("EventFilter::BuildEventInitSystem");

	memset(sspEvent_, 0, MAX_AMS_DESC_SIZE);
	sspEvent_[0] = (char)INIT_CONFIGURATION;
	sspEventLength_ = 1;
	AmsQueue::GetInstance()->PostPayload((unsigned char*)sspEvent_,sspEventLength_);

	memset(sspEvent_, 0, MAX_AMS_DESC_SIZE);
	sspEvent_[0] = (char)INIT_SYSTEM;
	sspEventLength_ = 1;

	AmsQueue::GetInstance()->PostPayload((unsigned char*)sspEvent_, sspEventLength_);
	
	sspEventLength_=0;
}

/******************************************************
*
******************************************************/
void EventFilter::BuildEventSignalLoss(long const channelObjectId, char const TransponderId)
{
	memset(sspEvent_, 0, MAX_AMS_DESC_SIZE);

	sspEvent_[0] = (char)SIGNAL_LOSS;
	PutChar(channelObjectId, (unsigned char*)(&sspEvent_[1]) );
	sspEvent_[5] = TransponderId;
	sspEventLength_ = 6;
}

/******************************************************
*
******************************************************/
void EventFilter::BuildEventSignalLock()
{
	memset(sspEvent_, 0, MAX_AMS_DESC_SIZE);

	sspEvent_[0] = (char)SIGNAL_LOCK;
	sspEventLength_ = 1;
}

/******************************************************
*
******************************************************/
void  EventFilter::BuildEventApgBoot(int const type)
{
	AMS_DEBUG_DEFINE_FUNC_INFO("EventFilter::BuildEventApgBoot");

	memset(sspEvent_, 0, MAX_AMS_DESC_SIZE);
	AMS_DEBUG_TRACE(("In BuildEventApgBoot type = %d\n",type));
	if (AMS_APG_BOOTSCAN == type)	
	{
		sspEvent_[0] = (char)APG_BOOTSCAN;
		AMS_DEBUG_TRACE(("In BuildEventApgBoot Set APG_BOOTSCAN sspEvent_ = %d\n",sspEvent_[0]));
	}
	else if (AMS_APG_BOOTEND == type)  
	{
		sspEvent_[0] = (char)APG_BOOTEND;
		AMS_DEBUG_TRACE(("In BuildEventApgBoot Set APG_BOOTEND sspEvent_ = %d\n",sspEvent_[0]));
	}
	else return;
	
	sspEventLength_ = 1;
}

/******************************************************
*
******************************************************/
void  EventFilter::PrintEvent()
{
#ifdef AMS_DEBUG
	AMS_DEBUG_DEFINE_FUNC_INFO("EventFilter::PrintEvent");

	AMS_DEBUG_TRACE(("=== printFile persistentFile =====\n"));
	AMS_DEBUG_RESET_BUF;
	for (int i = 0; i <= sspEventLength_; i++)
	{
		if( ( ( i % 10 ) == 0 ) && ( i != 0 ) )
		{
			AMS_DEBUG_OUT_TRACE;
		}
		else
		{
			AMS_DEBUG_ADD_2_BUF(("-"));
		}
		AMS_DEBUG_ADD_2_BUF(("%02x", sspEvent_[i] & 0xFF));
	}
	AMS_DEBUG_OUT_TRACE;
	AMS_DEBUG_TRACE(("==================================\n"));
#endif
}

/******************************************************
*
******************************************************/
void EventFilter::PrintState(CoreEventState *state)
{
#ifdef AMS_DEBUG
	AMS_DEBUG_DEFINE_FUNC_INFO("EventFilter::PrintState");

	if(state == &liveState_)				{ AMS_DEBUG_TRACE(("State: CoreLiveState\n")); }
	else if(state == &playbackState_)       { AMS_DEBUG_TRACE(("State: CorePlaybackState\n")); }
	else if(state == &liveDeadState_)       { AMS_DEBUG_TRACE(("State: CoreLiveDeadState\n")); }
	else if(state == &playDeadState_)       { AMS_DEBUG_TRACE(("State: CorePlayDeadState\n")); }
	else if(state == &suspectedLiveState_)  { AMS_DEBUG_TRACE(("State: CoreSuspectedLiveState\n")); }
	else if(state == &initState_ )			{ AMS_DEBUG_TRACE(("State: CoreInitState\n" )); }
	else 									{ AMS_DEBUG_TRACE(("State: Unknown\n")); }
#endif
}

