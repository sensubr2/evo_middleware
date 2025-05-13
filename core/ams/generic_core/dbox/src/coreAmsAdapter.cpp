#include <string.h>
#include <amsportinglayer/inc/System.h>
#include <framework/inc/amsEvents.h>
#include <framework/inc/outBuffer.h>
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

	
    AMS_PL_INTERACTIVE_APP_LOADED *pl, ams_pl;
	pl = &ams_pl;
	memcpy(pl, payload, sizeof(AMS_PL_INTERACTIVE_APP_LOADED));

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

	AMS_PL_INTERACTIVE_APP_LOADED *pl, ams_pl;
	pl = &ams_pl;
	memcpy(pl, payload, sizeof(AMS_PL_INTERACTIVE_APP_LOADED));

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

	AMS_PL_INTERACTIVE_APP_PRIVATE_DATA *pl, ams_pl;
	pl = &ams_pl;
	memcpy(pl, payload, sizeof(AMS_PL_INTERACTIVE_APP_PRIVATE_DATA));

    appId   = pl->application_id;
	provId  = pl->provider_id;
	
	context->BuildEventAppData(appId, provId, pl->data);
}

/******************************************************
*
******************************************************/
void  CoreEventState::COMPONENT_DATA_Event(EventFilter *context, char* payload)
{
	AMS_DEBUG_DEFINE_FUNC_INFO("CoreEventState::COMPONENT_DATA_Event");

	unsigned char compId;
	unsigned char dataType;
	unsigned short dataSize;

	AMS_PL_COMPONENT_PRIVATE_DATA *pl, ams_pl;
	pl = &ams_pl;
	memcpy(pl, payload, sizeof(AMS_PL_COMPONENT_PRIVATE_DATA));

	compId   = pl->component_id;
	dataType = pl->data_usage_type;
	dataSize = pl->data_size;

	
	context->BuildEventCompData(compId, dataType,dataSize, pl->data);
}

/******************************************************
*
******************************************************/
void  CoreEventState::BOOTUP_Event(EventFilter *context, char* payload)
{
	AMS_DEBUG_DEFINE_FUNC_INFO("CoreEventState::BOOTUP_Event");
	AMS_UCHAR reboot_reason;

	AMS_PL_BOOTUP *pl, ams_pl;
	pl = &ams_pl;
	AMS_Memcpy(pl, payload, sizeof(AMS_PL_BOOTUP));

	reboot_reason = pl->reboot_reason;
	context->BuildEventBootup(reboot_reason);
}

/******************************************************
*
******************************************************/
void  CoreEventState::STANDBY_STATUS_Event(EventFilter *context, char* payload)
{
	AMS_DEBUG_DEFINE_FUNC_INFO("CoreEventState::STANDBY_STATUS_Event");

	char standby_mode;

	AMS_PL_OPERATING_MODE *pl, ams_pl;
	pl = &ams_pl;
	memcpy(pl, payload, sizeof(AMS_PL_OPERATING_MODE));

	standby_mode = (char)pl->standby_mode;
	context->BuildEventStandby(standby_mode);
}

/******************************************************
*
******************************************************/
void CoreEventState::SERVICE_STATUS_Event(EventFilter *, char* payload)
{
	AMS_DEBUG_DEFINE_FUNC_INFO("CoreEventState::SERVICE_STATUS_Event");

	
	AMS_PL_SERVICE_STATUS *pl, ams_pl;
	pl = &ams_pl;
	memcpy(pl, payload, sizeof(AMS_PL_SERVICE_STATUS));

#ifdef AMS_DEBUG 
	AMS_DEBUG_TRACE(("AMS: SERVICE_STATUS_Event. service_id= %d, transport_stream_id = %d, original network id = %d, ",
		pl->service_ref.service_id, pl->service_ref.transport_stream_id, pl->service_ref.original_network_id));
	AMS_DEBUG_TRACE(("xcon= %d ,tuner_id= %d",pl->xconnection, pl->tuner_id));
	switch(pl->status){
		case AMS_SS_STARTUP:
			AMS_DEBUG_TRACE(("component status = AMS_SS_STARTUP, "));
			break;
		case AMS_SS_AWAITING_SIGNAL_LOCK:
			AMS_DEBUG_TRACE(("component status = AMS_SS_AWAITING_SIGNAL_LOCK, "));
			break;
		case AMS_SS_NO_SIGNAL_LOCK:
			AMS_DEBUG_TRACE(("component status = AMS_SS_NO_SIGNAL_LOCK, "));
			break;
		case AMS_SS_NO_SERVICE_SELECTED:
			AMS_DEBUG_TRACE(("component status = AMS_SS_NO_SERVICE_SELECTED, "));
			break;
		case AMS_SS_AWAITING_SERVICE_INFORMATION:
			AMS_DEBUG_TRACE(("component status = AMS_SS_AWAITING_SERVICE_INFORMATION, "));
			break;
		case AMS_SS_SERVICE_UNAVAILABLE:
			AMS_DEBUG_TRACE(("component status = AMS_SS_SERVICE_UNAVAILABLE, "));
			break;
		case AMS_SS_SERVICE_RUNNING:
			AMS_DEBUG_TRACE(("component status = AMS_SS_SERVICE_RUNNING, "));
			break;
		default:
			AMS_DEBUG_TRACE(("component status is unrecognized!!!, "));
			break;
	}
#endif /*DEBUG*/

	unsigned short length = 0;

	unsigned char buf[MAX_AMS_DESC_SIZE]; 
	OutBufferBe b(buf);
	
	if (pl->status == AMS_SS_NO_SIGNAL_LOCK){
		AMS_DEBUG_TRACE(("AMS: Signal loss on service %02x transponder %02x tuner %02x\n", pl->service_ref.service_id, pl->service_ref.transport_stream_id, pl->tuner_id));
        b << (char)SIGNAL_LOSS 
          << pl->tuner_id
		  << (unsigned long)(pl->service_ref.original_network_id)
		  << (unsigned long)(pl->service_ref.transport_stream_id)
		  << pl->service_ref.service_id;
        
		length = 17;
	}

	if(pl->status == AMS_SS_SERVICE_RUNNING || pl->status == AMS_SS_NO_SERVICE_SELECTED||
		pl->status == AMS_SS_AWAITING_SERVICE_INFORMATION ||	pl->status == AMS_SS_SERVICE_UNAVAILABLE){
			
			AMS_DEBUG_TRACE(("AMS: Service Running on service %02x, tuner %02x\n", pl->service_ref.service_id, pl->tuner_id));
		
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
	AMS_DEBUG_DEFINE_FUNC_INFO("CoreInitState::SERVICE_STATUS_Event");

	
	AMS_PL_SERVICE_STATUS *pl, ams_pl;
	pl = &ams_pl;
	memcpy(pl, payload, sizeof(AMS_PL_SERVICE_STATUS));

#ifdef AMS_DEBUG 
	AMS_DEBUG_TRACE(("AMS: STREAM_STATUS_Event. service_id= %d, transport_stream_id = %d, original network id = %d, ",
		pl->service_ref.service_id, pl->service_ref.transport_stream_id, pl->service_ref.original_network_id));
	AMS_DEBUG_TRACE(("xcon= %d ,tuner_id= %d",pl->xconnection, pl->tuner_id));
	switch(pl->status){
		case AMS_SS_STARTUP:
			AMS_DEBUG_TRACE(("component status = AMS_SS_STARTUP, "));
			break;
		case AMS_SS_AWAITING_SIGNAL_LOCK:
			AMS_DEBUG_TRACE(("component status = AMS_SS_AWAITING_SIGNAL_LOCK, "));
			break;
		case AMS_SS_NO_SIGNAL_LOCK:
			AMS_DEBUG_TRACE(("component status = AMS_SS_NO_SIGNAL_LOCK, "));
			break;
		case AMS_SS_NO_SERVICE_SELECTED:
			AMS_DEBUG_TRACE(("component status = AMS_SS_NO_SERVICE_SELECTED, "));
			break;
		case AMS_SS_AWAITING_SERVICE_INFORMATION:
			AMS_DEBUG_TRACE(("component status = AMS_SS_AWAITING_SERVICE_INFORMATION, "));
			break;
		case AMS_SS_SERVICE_UNAVAILABLE:
			AMS_DEBUG_TRACE(("component status = AMS_SS_SERVICE_UNAVAILABLE, "));
			break;
		case AMS_SS_SERVICE_RUNNING:
			AMS_DEBUG_TRACE(("component status = AMS_SS_SERVICE_RUNNING, "));
			break;
		default:
			AMS_DEBUG_TRACE(("component status is unrecognized!!!, "));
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

	AMS_PL_SERVICE_STATUS *pl, ams_pl;
	pl = &ams_pl;
	memcpy(pl, payload, sizeof(AMS_PL_SERVICE_STATUS));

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
	
	AMS_PL_STREAM_STATUS *pl, ams_pl;
	pl = &ams_pl;
	memcpy(pl, payload, sizeof(AMS_PL_STREAM_STATUS));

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
	AMS_DEBUG_DEFINE_FUNC_INFO("EventFilter::SetEvent");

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
	case AMS_EV_COMPONENT_PRIVATE_DATA:
		{
            currentState_->COMPONENT_DATA_Event(this, payload);
		}
		break;
	case AMS_EV_BOOTUP:
		{
			currentState_->BOOTUP_Event(this, payload);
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
void  EventFilter::BuildEventProgram(char const eventType,unsigned short const networkId, unsigned short const transponderId, unsigned long const serviceId)
{
	AMS_DEBUG_DEFINE_FUNC_INFO("EventFilter::BuildEventProgram");

	memset(sspEvent_, 0, MAX_AMS_DESC_SIZE);

	OutBufferBe b((unsigned char *)sspEvent_);

	b   << eventType
		<< (unsigned long)networkId
		<< (unsigned long)transponderId
		<< serviceId;

	AMS_DEBUG_TRACE(("AMS: eventType = %d, networkId = %d, transponderId = %d, serviceId = %d\n", eventType, networkId, transponderId, serviceId));
	sspEventLength_ = 13;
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
void  EventFilter::BuildEventCompData(unsigned char const comp_id, unsigned char const data_type,unsigned short const data_size,  AMS_UCHAR *data)
{
	AMS_DEBUG_DEFINE_FUNC_INFO("EventFilter::BuildEventCompData");

	memset(sspEvent_, 0, MAX_AMS_DESC_SIZE);
	OutBufferBe b((unsigned char *)sspEvent_);

	if(data_size <= (unsigned short)AMS_MAX_COMPONENT_PRIVATE_DATA_SIZE)
	{
           b.SetIdx(data_size);
  	}
	else
	{
        b.SetIdx(AMS_MAX_COMPONENT_PRIVATE_DATA_SIZE);
		AMS_DEBUG_TRACE(("Error the data length > %d \n", AMS_MAX_COMPONENT_PRIVATE_DATA_SIZE));
	}

	b   << (char)COMPONENT_DATA
		<< comp_id
		<< data_type
		<< data_size
		<< (char *)data;


	sspEventLength_ = b.GetBufLength();

	AMS_DEBUG_TRACE(("Get COMPONENT_DATA event size = %d\n", sspEventLength_));
}

/******************************************************
*
******************************************************/
void  EventFilter::BuildEventBootup(AMS_UCHAR reboot_reason)
{
	AMS_DEBUG_DEFINE_FUNC_INFO("EventFilter::BuildEventBootup");

	memset(sspEvent_, 0, MAX_AMS_DESC_SIZE);
	sspEvent_[0] = (char)BOOTUP_DATA;
	sspEvent_[1] = (char)reboot_reason;
	sspEventLength_ = 2;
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
	AmsQueue::GetInstance()->PostPayload((unsigned char*)sspEvent_,sspEventLength_);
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
	else if(state == &initState_ )			{ AMS_DEBUG_TRACE(("State: CoreInitState\n" )); }
	else 									{ AMS_DEBUG_TRACE(("State: Unknown\n")); }
#endif
}

