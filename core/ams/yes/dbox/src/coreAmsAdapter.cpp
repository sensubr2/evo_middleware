#include <string.h>
#include <amsportinglayer/inc/System.h>
#include <framework/inc/amsEvents.h>
#include <framework/inc/outBuffer.h>
#include "coreAmsAdapter.h"
#include "amsdebug.h"
#include "amsQueue.h"

/******************************************************
*
******************************************************/
void  CoreEventState::STREAM_STATUS_Event(EventFilter*, char* )
{
	AMS_Debug(("CoreEventState::STREAM_STATUS_Event \n"));
}

/******************************************************
*
******************************************************/
void  CoreEventState::XCONNECTIO_NEW_STATUS_Event(EventFilter*, char* payload)
{
	AMS_PL_XCONNECTION_NEW_STATUS *pl = (AMS_PL_XCONNECTION_NEW_STATUS*)(payload);
   AMS_Debug(("CoreEventState::XCONNECTIO_NEW_STATUS_Event xcon= %d \n",pl->xconnection));
}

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
	
#ifdef AMS_DEBUG 
	AMS_Debug(("AMS: SERVICE_STATUS_Event. service_id= %d, transport_stream_id = %d, original network id = %d, ",
		pl->service_ref.service_id, pl->service_ref.transport_stream_id, pl->service_ref.original_network_id));
	AMS_Debug(("xcon= %d ,tuner_id= %d",pl->xconnection, pl->tuner_id));
	switch(pl->status){
		case AMS_SS_STARTUP:
			AMS_Debug(("component status = AMS_SS_STARTUP, "));
			break;
		case AMS_SS_AWAITING_SIGNAL_LOCK:
			AMS_Debug(("component status = AMS_SS_AWAITING_SIGNAL_LOCK, "));
			break;
		case AMS_SS_NO_SIGNAL_LOCK:
			AMS_Debug(("component status = AMS_SS_NO_SIGNAL_LOCK, "));
			break;
		case AMS_SS_NO_SERVICE_SELECTED:
			AMS_Debug(("component status = AMS_SS_NO_SERVICE_SELECTED, "));
			break;
		case AMS_SS_AWAITING_SERVICE_INFORMATION:
			AMS_Debug(("component status = AMS_SS_AWAITING_SERVICE_INFORMATION, "));
			break;
		case AMS_SS_SERVICE_UNAVAILABLE:
			AMS_Debug(("component status = AMS_SS_SERVICE_UNAVAILABLE, "));
			break;
		case AMS_SS_SERVICE_RUNNING:
			AMS_Debug(("component status = AMS_SS_SERVICE_RUNNING, "));
			break;
		default:
			AMS_Debug(("component status is unrecognized!!!, "));
			break;
	}
#endif /*DEBUG*/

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
void  CoreInitState::SERVICE_STATUS_Event(EventFilter *context, char* payload)
{
	AMS_PL_SERVICE_STATUS *pl = (AMS_PL_SERVICE_STATUS*)(payload);

#ifdef AMS_DEBUG 
	AMS_Debug(("AMS: STREAM_STATUS_Event. service_id= %d, transport_stream_id = %d, original network id = %d, ",
		pl->service_ref.service_id, pl->service_ref.transport_stream_id, pl->service_ref.original_network_id));
	AMS_Debug(("xcon= %d ,tuner_id= %d",pl->xconnection, pl->tuner_id));
	switch(pl->status){
		case AMS_SS_STARTUP:
			AMS_Debug(("component status = AMS_SS_STARTUP, "));
			break;
		case AMS_SS_AWAITING_SIGNAL_LOCK:
			AMS_Debug(("component status = AMS_SS_AWAITING_SIGNAL_LOCK, "));
			break;
		case AMS_SS_NO_SIGNAL_LOCK:
			AMS_Debug(("component status = AMS_SS_NO_SIGNAL_LOCK, "));
			break;
		case AMS_SS_NO_SERVICE_SELECTED:
			AMS_Debug(("component status = AMS_SS_NO_SERVICE_SELECTED, "));
			break;
		case AMS_SS_AWAITING_SERVICE_INFORMATION:
			AMS_Debug(("component status = AMS_SS_AWAITING_SERVICE_INFORMATION, "));
			break;
		case AMS_SS_SERVICE_UNAVAILABLE:
			AMS_Debug(("component status = AMS_SS_SERVICE_UNAVAILABLE, "));
			break;
		case AMS_SS_SERVICE_RUNNING:
			AMS_Debug(("component status = AMS_SS_SERVICE_RUNNING, "));
			break;
		default:
			AMS_Debug(("component status is unrecognized!!!, "));
			break;
	}
#endif /*DEBUG*/

	if (pl->status == AMS_SS_SERVICE_RUNNING){
		context->xconnection_ = pl->xconnection;
		context->BuildEventInitSystem();

		context->BuildEventProgram(PROGRAM_OPEN, pl->service_ref.original_network_id, pl->service_ref.transport_stream_id, pl->service_ref.service_id);
		context->currentState_ = &context->liveState_;
	}
}
/******************************************************
*
******************************************************/
void  CoreLiveState::SERVICE_STATUS_Event(EventFilter *context, char *payload)
{
	CoreEventState::SERVICE_STATUS_Event(context,payload);

	AMS_PL_SERVICE_STATUS *pl = (AMS_PL_SERVICE_STATUS*)(payload);
	/*if(pl->xconnection != context->xconnection_) 
                return;*/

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
	/*if(pl->xconnection != context->xconnection_) return;*/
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
	else if(state == &initState_ )			AMS_Debug(("[AMS]State: CoreInitState\n" ));
	else 									AMS_Debug(("[AMS]State: Unknown\n"));
}

