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
	AMS_Memcpy(pl, payload, sizeof(AMS_PL_INTERACTIVE_APP_LOADED));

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
	AMS_Memcpy(pl, payload, sizeof(AMS_PL_INTERACTIVE_APP_LOADED));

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
	AMS_Memcpy(pl, payload,sizeof(AMS_PL_INTERACTIVE_APP_PRIVATE_DATA));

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
	AMS_Memcpy(pl, payload, sizeof(AMS_PL_COMPONENT_PRIVATE_DATA));

	compId   = pl->component_id;
	dataType = pl->data_usage_type;
	dataSize = pl->data_size;

	
	context->BuildEventCompData(compId, dataType,dataSize, pl->data);
}

/******************************************************
*
******************************************************/
void  CoreEventState::VOD_DOWNLOAD_Event(EventFilter *context, char* payload)
{
	AMS_DEBUG_DEFINE_FUNC_INFO("CoreEventState::VOD_DOWNLOAD_Event");

	unsigned long program_id;
	AMS_VOD_DOWNLOAD_STATUS download_stat;
	AMS_VOD_DOWNLOAD_COMPLETION_STATUS completion_stat;
	AMS_VOD_DOWNLOAD_STOP_REASON stop_reas;

    AMS_PL_VOD_DOWNLOAD *pl, ams_pl;
    pl = &ams_pl;
    AMS_Memcpy(pl, payload, sizeof(AMS_PL_VOD_DOWNLOAD));

	program_id		= pl->xtv_program_id;
	download_stat	= pl->download_status;
	completion_stat	= pl->completion_status;
	stop_reas		= pl->stop_reason;

	context->BuildEventVodDownload(program_id, download_stat, completion_stat, stop_reas);
}

/******************************************************
*
******************************************************/
void  CoreEventState::VOD_PURCHASE_Event(EventFilter *context, char* payload)
{
	AMS_DEBUG_DEFINE_FUNC_INFO("CoreEventState::VOD_PURCHASE_Event");

	unsigned long offer_id;
	unsigned long purchase_status;

	AMS_PL_VOD_PURCHASE *pl, ams_pl;
	pl = &ams_pl;
	AMS_Memcpy(pl, payload, sizeof(AMS_PL_VOD_PURCHASE));

	offer_id = pl->offer_id;
	purchase_status = pl->purchase_status;

	context->BuildEventVodPurchase(offer_id, purchase_status);
}

/******************************************************
*
******************************************************/
void  CoreEventState::VOD_BOOKING_Event(EventFilter *context, char* payload)
{
	AMS_DEBUG_DEFINE_FUNC_INFO("CoreEventState::VOD_BOOKING_Event");

	unsigned long prog_id;
	unsigned long classification_id;
	unsigned long offer_id;

	AMS_PL_VOD_BOOKING *pl, ams_pl;
	pl = &ams_pl;
	AMS_Memcpy(pl, payload, sizeof(AMS_PL_VOD_BOOKING));

	prog_id = pl->xtv_program_id;
	classification_id = pl->vod_classification_id;
	offer_id = pl->offer_id;

	context->BuildEventVodBooking(prog_id, classification_id, offer_id);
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
	AMS_Memcpy(pl, payload, sizeof(AMS_PL_OPERATING_MODE));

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
	AMS_Memcpy(pl, payload, sizeof(AMS_PL_SERVICE_STATUS));

	unsigned short length = 0;

	unsigned char buf[MAX_AMS_DESC_SIZE]; 
	OutBufferBe b(buf);
	
	if (pl->status == AMS_SS_NO_SIGNAL_LOCK){
		AMS_DEBUG_TRACE(("Signal loss on service 0X%02x transponder 0X%02x tuner 0X%02x\n",
						pl->service_ref.service_id,
						pl->service_ref.transport_stream_id,
						pl->tuner_id));
        b << (char)SIGNAL_LOSS 
          << pl->tuner_id
		  << (unsigned long)(pl->service_ref.original_network_id) 
		  << (unsigned long)(pl->service_ref.transport_stream_id)
		  << pl->service_ref.service_id;
        
		length = 17;
	}

	if( pl->status == AMS_SS_SERVICE_RUNNING ||
		pl->status == AMS_SS_NO_SERVICE_SELECTED ||
		pl->status == AMS_SS_AWAITING_SERVICE_INFORMATION ||
		pl->status == AMS_SS_SERVICE_UNAVAILABLE )
	{
		AMS_DEBUG_TRACE(("Running on service 0X%02x, tuner 0X%02x\n",
						pl->service_ref.service_id, pl->tuner_id));
		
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
	AMS_DEBUG_DEFINE_FUNC_INFO("CoreInitState::XCONNECTIO_NEW_STATUS_Event");

	AMS_PL_XCONNECTION_NEW_STATUS *pl, ams_pl;
	pl = &ams_pl;
	AMS_Memcpy(pl, payload, sizeof(AMS_PL_XCONNECTION_NEW_STATUS));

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

	
	AMS_PL_XCONNECTION_NEW_STATUS *pl, ams_pl;
	pl = &ams_pl;
	AMS_Memcpy(pl, payload, sizeof(AMS_PL_XCONNECTION_NEW_STATUS));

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

	AMS_PL_SERVICE_STATUS *pl, ams_pl;
	pl = &ams_pl;
	AMS_Memcpy(pl, payload, sizeof(AMS_PL_SERVICE_STATUS));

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
	AMS_DEBUG_DEFINE_FUNC_INFO("CoreLiveState::XCONNECTIO_NEW_STATUS_Event");

	AMS_PL_XCONNECTION_NEW_STATUS *pl, ams_pl;
	pl = &ams_pl;
	AMS_Memcpy(pl, payload, sizeof(AMS_PL_XCONNECTION_NEW_STATUS));
	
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
	AMS_DEBUG_DEFINE_FUNC_INFO("CoreLiveState::SERVICE_STATUS_Event");

	CoreEventState::SERVICE_STATUS_Event(context,payload);
    
	AMS_PL_SERVICE_STATUS *pl, ams_pl;
	pl = &ams_pl;
	AMS_Memcpy(pl, payload, sizeof(AMS_PL_SERVICE_STATUS));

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
	AMS_DEBUG_DEFINE_FUNC_INFO("CoreLiveState::STREAM_STATUS_Event");

	AMS_PL_STREAM_STATUS *pl, ams_pl;
	pl = &ams_pl;
	AMS_Memcpy(pl, payload, sizeof(AMS_PL_STREAM_STATUS));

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
	AMS_DEBUG_DEFINE_FUNC_INFO("CorePlaybackState::XCONNECTIO_NEW_STATUS_Event");

	AMS_PL_XCONNECTION_NEW_STATUS *pl, ams_pl;
	pl = &ams_pl;
	AMS_Memcpy(pl, payload, sizeof(AMS_PL_XCONNECTION_NEW_STATUS));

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

	AMS_PL_XCONNECTION_NEW_STATUS *pl, ams_pl;
	pl = &ams_pl;
	AMS_Memcpy(pl, payload, sizeof(AMS_PL_XCONNECTION_NEW_STATUS));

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
	AMS_DEBUG_DEFINE_FUNC_INFO("CorePlayDeadState::XCONNECTIO_NEW_STATUS_Event");

	AMS_PL_XCONNECTION_NEW_STATUS *pl, ams_pl;
	pl = &ams_pl;
	AMS_Memcpy(pl, payload, sizeof(AMS_PL_XCONNECTION_NEW_STATUS));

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
	case AMS_EV_COMPONENT_PRIVATE_DATA:
		{
            currentState_->COMPONENT_DATA_Event(this, payload);
	AMS_DEBUG_TRACE(("AMS_EV_COMPONENT_PRIVATE_DATA: payload %d \n", payload[0]));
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
	case AMS_EV_VOD_DOWNLOAD:
		{
			currentState_->VOD_DOWNLOAD_Event(this, payload);
			AMS_DEBUG_TRACE(("AMS_EV_VOD_DOWNLOAD: payload %d \n", payload[0]));
		}
		break;
	case AMS_EV_VOD_PURCHASE:
	{
		currentState_->VOD_PURCHASE_Event(this, payload);
		AMS_DEBUG_TRACE(("AMS_EV_VOD_PURCHASE: payload %d \n", payload[0]));
	}
		break;
	case AMS_EV_VOD_BOOKING:
	{
		currentState_->VOD_BOOKING_Event(this, payload);
		AMS_DEBUG_TRACE(("AMS_EV_VOD_BOOKING: payload %d \n", payload[0]));
	}
		break;
	case AMS_EV_BOOTUP:
	{
		currentState_->BOOTUP_Event(this, payload);
		AMS_DEBUG_TRACE(("AMS_EV_BOOTUP: payload %d \n", payload[0]));
	}
		break;
	default:
			AMS_DEBUG_TRACE(("default: payload 0x%02X \n", payload[0]));
			AMS_DEBUG_TRACE(("default: eventId : %d\n", eventId));
		break;
	}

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
    switch(streamTag)
    {
        case AMS_CT_VIDEO:
            {
                sspEvent_[1] = 'V';  
                PutChar(streamId, (unsigned char*)(&sspEvent_[2]) );
            }
            break;

        case AMS_CT_AUDIO:
            {
                sspEvent_[1] = 'A';  
                PutChar(streamId, (unsigned char*)(&sspEvent_[2]) );
            }
            break;

        case AMS_CT_DSMCC:
        case AMS_CT_SUBTITLES:
        case AMS_CT_CLOSED_CAPTION:
        case AMS_CT_DATA:
        case AMS_CT_DUMMY:
        case AMS_CT_PRIVATE_TRIGGER:
        case AMS_CT_TELETEXT:
            {
                sspEvent_[1] = 'D';  
                PutChar(streamId, (unsigned char*)(&sspEvent_[2]) );
            }
            break;

        default:
            AMS_DEBUG_TRACE(("default: Invalid StreamTag \n"));
            break;
    }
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
    switch(streamTag)
    {
        case AMS_CT_VIDEO:
            {
                sspEvent_[1] = 'V';  
            }
            break;

        case AMS_CT_AUDIO:
            {
                sspEvent_[1] = 'A';  
            }
            break;

        case AMS_CT_DSMCC:
        case AMS_CT_SUBTITLES:
        case AMS_CT_CLOSED_CAPTION:
        case AMS_CT_DATA:
        case AMS_CT_DUMMY:
        case AMS_CT_PRIVATE_TRIGGER:
        case AMS_CT_TELETEXT:
            {
                sspEvent_[1] = 'D';  
            }
            break;

        default:
            AMS_DEBUG_TRACE(("default: Invalid StreamTag \n"));
            break;
    }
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
void  EventFilter::BuildEventVodDownload(unsigned long const prog_id, unsigned long const download_stat,
										 unsigned long const completion_stat,  unsigned long const stop_reas)
{
	AMS_DEBUG_DEFINE_FUNC_INFO("EventFilter::BuildEventVodDownload");

	memset(sspEvent_, 0, MAX_AMS_DESC_SIZE);
	OutBufferBe b((unsigned char *)sspEvent_);

	b   << (char)VOD_DOWNLOAD
		<< prog_id
		<< download_stat
		<< completion_stat
		<< stop_reas;

	sspEventLength_ = b.GetBufLength();

    AMS_DEBUG_TRACE(("Get VOD_DOWNLOAD event size = %d\n", sspEventLength_));
    AMS_DEBUG_TRACE(("prog_id = %d\n", prog_id));
}


/******************************************************
*
******************************************************/
void  EventFilter::BuildEventVodPurchase(unsigned long const offer_id, unsigned long const purchase_status)
{
	AMS_DEBUG_DEFINE_FUNC_INFO("EventFilter::BuildEventVodPurchase");

	memset(sspEvent_, 0, MAX_AMS_DESC_SIZE);
	OutBufferBe b((unsigned char *)sspEvent_);

	b   << (char)VOD_PURCHASE
		<< offer_id
		<< purchase_status;

	sspEventLength_ = b.GetBufLength();

	AMS_DEBUG_TRACE(("Get VOD_PURCHASE event size = %d\n", sspEventLength_));
	AMS_DEBUG_TRACE(("offer_id = %d purchase_status = %d\n", offer_id, purchase_status));
}

/******************************************************
*
******************************************************/
void  EventFilter::BuildEventVodBooking(unsigned long const prog_id, unsigned long const classification_id, unsigned long const offer_id)
{
	AMS_DEBUG_DEFINE_FUNC_INFO("EventFilter::BuildEventVodBooking");

	memset(sspEvent_, 0, MAX_AMS_DESC_SIZE);
	OutBufferBe b((unsigned char *)sspEvent_);

	b   << (char)VOD_BOOKING
		<< prog_id
		<< classification_id
		<< offer_id;

	sspEventLength_ = b.GetBufLength();

	AMS_DEBUG_TRACE(("Get VOD_BOOKING event size = %d\n", sspEventLength_));
	AMS_DEBUG_TRACE(("prog_id = %d classification_id = %d offer_id = %d\n", prog_id, classification_id, offer_id));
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

	sspEventLength_=0;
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

