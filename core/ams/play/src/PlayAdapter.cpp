#include <play/inc/PlayAdapter.h>
#include <framework/inc/amsEvents.h>
#include <framework/inc/outBuffer.h>
#include <framework/inc/PscClient.h>
#include <amsportinglayer/inc/System.h>
#include <amsportinglayer/inc/Timer.h>
#include "amsQueue.h"
#include "amsDebug.h"
#include "configParams.h"
#ifdef AMS_REMOTE_PB_LOGGING
#include "amsRemotePBLogging.h"
#endif

AMS_DEBUG_DEFINE_FILE_INFO("playAdapter.cpp");

/****************************************************
*
****************************************************/
PlayAdapter::PlayAdapter()
{
	AMS_DEBUG_DEFINE_FUNC_INFO("PlayAdapter::PlayAdapter");

	PscClient::GetInstance()->AddObserver(this);
	SetClientId(PscClient::GetClientId());
#ifndef FEATURE_USB_XTVLITE  
	OpenCatalog(E_XFILTER_RECORD_AND_MARKED_DELETED);
#endif
}

/****************************************************
*
****************************************************/
int PlayAdapter::ResetPDLValues()
{
#ifdef DO_NOT_RESET_PDL_VALUES
	return 0;
#else
	return 1;
#endif
}

/****************************************************
*
****************************************************/
int PlayAdapter::ResetBDLValues()
{
	return 1;
}

PB_ReportType PlayAdapter::GetReportType()
{
	PB_ReportType ret = PB_REGULAR;
#ifdef AMS_REMOTE_PB_LOGGING
	AMS_REMOTE_CONTENT_LOGGING_DETAILS * pDetails;
#endif

#ifdef AMS_REMOTE_PB_LOGGING
	if (is_mrdvr)
	{
		pDetails = (AMS_REMOTE_CONTENT_LOGGING_DETAILS *) remote_pb_info.ex_content_logging_details;
		if(pDetails->details.mrdvr_content_details.booking_details.base_type == AMS_BOOKING_BASE_TYPE_DOWNLOAD) {
			ret = PB_PDL;
		}
		else {
			ret = PB_REGULAR;
		}
	}
	else
#endif
	{
		if(IsPDLEvent())
		{
			if(ResetPDLValues()){
				ret = PB_RESET;
			}
			else{
				ret = PB_PDL;
			}
		}
		else if (IsRecordBDL()){
			if(ResetBDLValues()){
				ret = PB_RESET;
			}
			else{
				ret = PB_BDL;
			}
		}
	}
	return ret;
}

/****************************************************
*
****************************************************/
void PlayAdapter::ProcessNotification(unsigned short, void* payload)
{
	AMS_DEBUG_DEFINE_FUNC_INFO("PlayAdapter::ProcessNotification");

	unsigned char buf[MAX_AMS_DESC_SIZE];
	AMS_Memset(buf,0,MAX_AMS_DESC_SIZE);
	PB_ReportType pbrt;

	OutBufferBe b(buf);
	XCLIENT_notifyParams* params = (XCLIENT_notifyParams*)payload;

#ifdef AMS_PLAYBACK_EXTENDED_EVENT
	char server_id[AMS_MAX_ASSET_ID_LENGTH] = {0};
	unsigned char server_id_len = 0;
#endif

#ifdef DO_NOT_RESET_PDL_VALUES	
	char asset_id[XCATALOG_XTV_S_ASSET_ID_LEN];
	char group_id[XCATALOG_CONTENT_ID_MAX_LEN];
	char content_id[XCATALOG_CONTENT_ID_MAX_LEN];
	unsigned char group_id_len = 0u, content_id_len = 0u;
	char asset_id_len = 0u;
	AMS_Memset(asset_id, 0, sizeof(asset_id));
	AMS_Memset(group_id, 0, sizeof(group_id));
	AMS_Memset(content_id, 0, sizeof(content_id));
#endif
		
	SetXconnection(params->identifier);
	/*if(FindCatProgHandle(GetCatProgramId(params->identifier)) != X_OK) return;*/

#ifdef AMS_REMOTE_PB_LOGGING
	IsMrdvrEvent();
#endif

	switch(params->reason){
	case E_XPVR_NOTIFY_START_PLAY:
		AMS_DEBUG_TRACE(("notify: E_XPVR_NOTIFY_START_PLAY = %d\n" , params->result.unsigned_val));
		if(FindCatProgHandle(GetCatProgramId(params->identifier)) != X_OK)
			break;
		SetLocatorEvent();
		pbrt = GetReportType();
		switch(pbrt){
		case PB_REGULAR:
			b << (unsigned char)PLAY_START 
			<< GetCatChannelObjectId()
			<< GetCatRecordedPosition()
			<< GetCatSpeed()
			<< IsReviewBuffer()
			<< GetCatChannelNetworkId()
			<< GetCatChannelStreamId()
			<< GetBookingType();
#ifdef AMS_PLAYBACK_EXTENDED_EVENT
			GetServerDetail(server_id, &server_id_len);
			b.SetIdx(server_id_len);
			b << server_id_len
			<< server_id;
#endif
			break;
#ifdef DO_NOT_RESET_PDL_VALUES
		case PB_PDL:
//			asset_id_len = GetCatAssetIdLen();

			GetCatAssetId(asset_id, &asset_id_len);
			if(asset_id_len == 0){
				asset_id[0] = '0';
				asset_id_len = 1;
			}

			group_id_len = GetCatGroupIdLen();
			content_id_len = GetCatContentIdLen();
//			GetCatAssetId(asset_id);
			GetGroupId(group_id);
			GetContentId(content_id);
			startOffset = GetCatOffset(); /* Storing the offset value for RESUME watching */
			b.SetIdx(asset_id_len);
			b << (unsigned char)PLAY_START_PDL 
			<< asset_id_len
			<< asset_id
			<< startOffset
			<< GetCatSpeed();
			if(SetIpLocatorEvent() == X_OK){
					b << GetIpCatalogId();
			}
			else{				
				b	<< (long)0x0;
			}
			b.SetIdx(group_id_len);
			b	<< group_id_len
				<< group_id;
			b.SetIdx(content_id_len);
			b	<< content_id_len
				<< content_id;
#ifdef AMS_PLAYBACK_EXTENDED_EVENT
			GetServerDetail(server_id, &server_id_len);
			b.SetIdx(server_id_len);
			b << server_id_len
			<< server_id;
#endif
			break;
#endif
		case PB_BDL:
		case PB_RESET:
			b << (unsigned char)PLAY_START 
			<< (long)0xFFFFFFFF
			<< AmsTimer::GetCurrTime()
			<< (long)0x00
			<< (unsigned char)0x00
			<< (long)0x00
			<< (long)0x00
			<< (long)0x00;
			break;
		default:
			break;
		}
		break;
	case E_XPVR_NOTIFY_SPEED:
		AMS_DEBUG_TRACE(("notify: E_XPVR_NOTIFY_SPEED = %d\n" , params->result.signed_val));
		if(FindCatProgHandle(GetCatProgramId(params->identifier)) != X_OK)
			break;
		SetLocatorEvent();
		pbrt = GetReportType();
		switch(pbrt){
		case PB_REGULAR:
			b << (unsigned char)SPEED 
			<< GetCatChannelObjectId()
			<< GetCatRecordedPosition()
			<< GetCatSpeed(params->result.signed_val)
			<< IsReviewBuffer()
			<< GetCatChannelNetworkId()
			<< GetCatChannelStreamId()
			<< GetBookingType();
#ifdef AMS_PLAYBACK_EXTENDED_EVENT
			GetServerDetail(server_id, &server_id_len);
			b.SetIdx(server_id_len);
			b << server_id_len
			<< server_id;
#endif
			break;
#ifdef DO_NOT_RESET_PDL_VALUES
		case PB_PDL:
			GetCatAssetId(asset_id, &asset_id_len);
			if(asset_id_len == 0){
				asset_id[0] = '0';
				asset_id_len = 1;
			}
			b.SetIdx(asset_id_len);
			b << (unsigned char)SPEED_PDL 
			<< asset_id_len
			<< asset_id
			<< GetCatOffset()
			<< GetCatSpeed();
#ifdef PDL_PROPERTIES_EX
			group_id_len = GetCatGroupIdLen();
			content_id_len = GetCatContentIdLen();
			GetGroupId(group_id);
			GetContentId(content_id);
			if(SetIpLocatorEvent() == X_OK){
			b << GetIpCatalogId();
			}
			else{
			b << (long)0x0;
			}
			b.SetIdx(group_id_len);
			b << group_id_len
			<< group_id;
			b.SetIdx(content_id_len);
			b << content_id_len
			<< content_id;
#endif
#ifdef AMS_PLAYBACK_EXTENDED_EVENT
			GetServerDetail(server_id, &server_id_len);
			b.SetIdx(server_id_len);
			b << server_id_len
			<< server_id;
#endif
			break;
#endif
		case PB_BDL:
		case PB_RESET:
			b << (unsigned char)SPEED 
			<< (long)0xFFFFFFFF
			<< AmsTimer::GetCurrTime()
			<< (long)0x00
			<< (unsigned char)0x00
			<< (long)0x00
			<< (long)0x00
			<< (long)0x00;
			break;
		default:
			break;
		}
		break;
	case E_XPVR_NOTIFY_OFFSET:
		AMS_DEBUG_TRACE(("notify: E_XPVR_NOTIFY_OFFSET = %d " , params->result.unsigned_val));
		if(FindCatProgHandle(GetCatProgramId(params->identifier)) != X_OK)
			break;
		SetLocatorEvent();
		pbrt = GetReportType();
		switch(pbrt){
		case PB_REGULAR:
			b << (unsigned char)OFFSET 
			<< GetCatChannelObjectId()
			<< GetCatRecordedPosition()
			<< GetCatSpeed()
			<< IsReviewBuffer()
			<< GetCatChannelNetworkId()
			<< GetCatChannelStreamId()
			<< GetBookingType();
#ifdef AMS_PLAYBACK_EXTENDED_EVENT
			GetServerDetail(server_id, &server_id_len);
			b.SetIdx(server_id_len);
			b << server_id_len
			<< server_id;
#endif
			break;
#ifdef DO_NOT_RESET_PDL_VALUES
		case PB_PDL:
			GetCatAssetId(asset_id, &asset_id_len);
			if(asset_id_len == 0){
				asset_id[0] = '0';
				asset_id_len = 1;
			}
			endOffset = params->result.unsigned_val; /* Storing the offset value, that is the endOffset for PLAY_OFF_PDL */
			b.SetIdx(asset_id_len);
			b << (unsigned char)OFFSET_PDL 
			<< asset_id_len
			<< asset_id
			<< GetCatOffset()
			<< GetCatSpeed()
			<< startOffset
			<< params->result.unsigned_val; //End offset value
#ifdef PDL_PROPERTIES_EX
			group_id_len = GetCatGroupIdLen();
			content_id_len = GetCatContentIdLen();
			GetGroupId(group_id);
			GetContentId(content_id);
			if(SetIpLocatorEvent() == X_OK){
			b << GetIpCatalogId();
			}
			else{
			b << (long)0x0;
			}
			b.SetIdx(group_id_len);
			b << group_id_len
			<< group_id;
			b.SetIdx(content_id_len);
			b << content_id_len
			<< content_id;
#endif
			b << GetCatDuration();
#ifdef AMS_PLAYBACK_EXTENDED_EVENT
			GetServerDetail(server_id, &server_id_len);
			b.SetIdx(server_id_len);
			b << server_id_len
			<< server_id;
#endif
			break;
#endif
		case PB_BDL:
		case PB_RESET:
			b << (unsigned char)OFFSET 
			<< (long)0xFFFFFFFF
			<< AmsTimer::GetCurrTime()
			<< (long)0x00
			<< (unsigned char)0x00
			<< (long)0x00
			<< (long)0x00
			<< (long)0x00;
			break;
		default:
			break;
		}
		break;
		case E_XPVR_NOTIFY_STOP_PLAY:
		AMS_DEBUG_TRACE(("notify: E_XPVR_NOTIFY_STOP_PLAY = %d " , params->result.unsigned_val));
		if(FindCatProgHandle(GetCatProgramId(params->identifier)) != X_OK)
			break;
		SetLocatorEvent();
		pbrt = GetReportType();
		switch(pbrt){
		case PB_REGULAR:
			b << (unsigned char)PLAY_OFF
			<< GetCatChannelObjectId();
			break;
#ifdef DO_NOT_RESET_PDL_VALUES
		case PB_PDL:
			GetCatAssetId(asset_id, &asset_id_len);
			if(asset_id_len == 0){
				asset_id[0] = '0';
				asset_id_len = 1;
			}
			b.SetIdx(asset_id_len);
			b << (unsigned char)PLAY_OFF_PDL
			<< asset_id_len
			<< asset_id
			<< startOffset
			<< GetCatLastViewedPosition()
			<< GetCatDuration();
			break;
#endif
		case PB_BDL:
		case PB_RESET:
			b << (unsigned char)PLAY_OFF
			<< (long)0xFFFFFFFF
			<< AmsTimer::GetCurrTime()
			<< (long)0x00
			<< (unsigned char)0x00
			<< (long)0x00
			<< (long)0x00
			<< (long)0x00;
			break;
		default:
			break;
		}
		break;
	case E_XPVR_NOTIFY_REACHED_END:
		AMS_DEBUG_TRACE(("notify: E_XPVR_NOTIFY_REACHED_END = %d\n" , params->result.signed_val));
		if(FindCatProgHandle(GetCatProgramId(params->identifier)) != X_OK)
			break;
		SetLocatorEvent();
		pbrt = GetReportType();
		switch(pbrt){
		case PB_REGULAR:
			b << (unsigned char)PLAY_EOF
			<< GetCatChannelObjectId()
			<< GetCatRecordedPosition()
			<< IsReviewBuffer()
			<< GetCatChannelNetworkId()
			<< GetCatChannelStreamId()
			<< GetBookingType();
			break;
#ifdef DO_NOT_RESET_PDL_VALUES
		case PB_PDL:
			GetCatAssetId(asset_id, &asset_id_len);
			if(asset_id_len == 0){
				asset_id[0] = '0';
				asset_id_len = 1;
			}
			b.SetIdx(asset_id_len);
			b << (unsigned char)PLAY_EOF_PDL 
			<< asset_id_len
			<< asset_id
			<< GetCatOffset();
			break;
#endif
		case PB_BDL:
		case PB_RESET:
		    b << (unsigned char)PLAY_EOF
			<< (long)0XFFFFFFFF
			<< AmsTimer::GetCurrTime()
			<< (unsigned char)0x00
			<< (long)0x00
			<< (long)0x00
			<< (long)0x00;
			break;
		default:
			break;
		}
		break;
	default:		
		break;
	}

	FreeProgramHandle();

	if(b.GetBufLength() == 0)
	{
		return;
	}
	
	AmsQueue::GetInstance()->PostPayload(buf,b.GetBufLength());

}

void PlayAdapter::ProcessNotification(unsigned short message)
{
	if(message == INIT_PVR){
		OpenCatalog(E_XFILTER_RECORD_AND_MARKED_DELETED);
	}
}

#ifdef AMS_REMOTE_PB_LOGGING
void PlayAdapter::IsMrdvrEvent()
{
	AMS_DEBUG_DEFINE_FUNC_INFO("PlayAdapter::IsMrdvrEvent");

	is_mrdvr = XFALSE;
	XPVR_IsMRDVR(GetXconnection() , &is_mrdvr);

	if (is_mrdvr) {
		XPVR_GetRemotePlaybackDetails(GetXconnection(), &remote_pb_info);
	}

	AMS_DEBUG_TRACE(("is_mrdvr = %d\n", is_mrdvr));
}


XSTATUS PlayAdapter::FindCatProgHandle(XPROGRAM_ID id)
{
	AMS_DEBUG_DEFINE_FUNC_INFO("PlayAdapter::FindCatProgHandle");

	if((id == XPROGRAM_ID_ILLEGAL) && is_mrdvr) {
		return X_OK;
	}
	else {
		return PscAdapter::FindCatProgHandle(id);
	}
}


void PlayAdapter::FreeProgramHandle()
{
	AMS_DEBUG_DEFINE_FUNC_INFO("PlayAdapter::FreeProgramHandle");

	if(is_mrdvr) {
		SetXconnection(0);
	}
	else {
		PscAdapter::FreeProgramHandle();
	}
}


void PlayAdapter::SetLocatorEvent()
{
	AMS_DEBUG_DEFINE_FUNC_INFO("PlayAdapter::SetLocatorEvent");

	AMS_REMOTE_CONTENT_LOGGING_DETAILS * pDetails = NULL;
	if(is_mrdvr) {
		pDetails = (AMS_REMOTE_CONTENT_LOGGING_DETAILS *) remote_pb_info.ex_content_logging_details;
		locator_event_.service_id = pDetails->details.mrdvr_content_details.event_details.rec_event.service_ref.service_id;
		locator_event_.transport_stream_id = pDetails->details.mrdvr_content_details.event_details.rec_event.service_ref.transport_stream_id;
		locator_event_.original_network_id = pDetails->details.mrdvr_content_details.event_details.rec_event.service_ref.original_network_id;
	}
	else {
		PscAdapter::SetLocatorEvent();
	}
}


unsigned char PlayAdapter::IsReviewBuffer()
{
	AMS_DEBUG_DEFINE_FUNC_INFO("PlayAdapter::IsReviewBuffer");

	unsigned char is_review_buffer = XFALSE;

	if(!is_mrdvr) {
		is_review_buffer = PscAdapter::IsReviewBuffer();
	}

	return is_review_buffer;
}

void PlayAdapter::GetCatAssetId(char* data, char* data_len)
{
	AMS_DEBUG_DEFINE_FUNC_INFO("PlayAdapter::GetCatAssetId");

	AMS_REMOTE_CONTENT_LOGGING_DETAILS * pDetails = NULL;

	if(is_mrdvr) {
		pDetails = (AMS_REMOTE_CONTENT_LOGGING_DETAILS *) remote_pb_info.ex_content_logging_details;
		*data_len = pDetails->details.mrdvr_content_details.event_details.pdl_event.asset_id_length;
		AMS_Memcpy(data, pDetails->details.mrdvr_content_details.event_details.pdl_event.asset_id, *data_len);
	}
	else {
		PscAdapter::GetCatAssetId(data, data_len);
	}
	AMS_DEBUG_TRACE(("is_mrdvr = %d, AssetIdLength = %d, AssetId = %s \n", is_mrdvr, data_len, data));
}

char PlayAdapter::GetCatGroupIdLen()
{
	AMS_DEBUG_DEFINE_FUNC_INFO("PlayAdapter::GetCatGroupIdLen");

	char group_id_len = 0;

	if(!is_mrdvr) {
		group_id_len = PscAdapter::GetCatGroupIdLen();
	}
	AMS_DEBUG_TRACE(("is_mrdvr = %d, GroupIdLen = %d \n", is_mrdvr, (int)group_id_len));

	return group_id_len;
}

void PlayAdapter::GetGroupId(char* data)
{
	AMS_DEBUG_DEFINE_FUNC_INFO("PlayAdapter::GetGroupId");

	if(!is_mrdvr) {
		PscAdapter::GetGroupId(data);
	}
}

char PlayAdapter::GetCatContentIdLen()
{
	AMS_DEBUG_DEFINE_FUNC_INFO("PlayAdapter::GetCatContentIdLen");

	char content_id_len = 0;

	if(!is_mrdvr) {
		content_id_len = PscAdapter::GetCatContentIdLen();
	}
	AMS_DEBUG_TRACE(("is_mrdvr = %d, ContentIdLen = %d \n", is_mrdvr, (int)content_id_len));

	return content_id_len;
}

void PlayAdapter::GetContentId(char* data)
{
	AMS_DEBUG_DEFINE_FUNC_INFO("PlayAdapter::GetContentId");

	if(!is_mrdvr) {
		PscAdapter::GetContentId(data);
	}
}

XULONG PlayAdapter::GetIpCatalogId()
{
	AMS_DEBUG_DEFINE_FUNC_INFO("PlayAdapter::GetIpCatalogId");

	XULONG ret = X_ERROR;

	if(!is_mrdvr) {
		ret = PscAdapter::GetIpCatalogId();
	}

	return ret;
}

long PlayAdapter::GetCatDuration()
{
	AMS_DEBUG_DEFINE_FUNC_INFO("PlayAdapter::GetCatDuration");

	long duration_real;
	AMS_REMOTE_CONTENT_LOGGING_DETAILS * pDetails = NULL;

	if(is_mrdvr) {
		pDetails = (AMS_REMOTE_CONTENT_LOGGING_DETAILS *) remote_pb_info.ex_content_logging_details;
		duration_real = pDetails->details.mrdvr_content_details.duration_real;
	}
	else {
		duration_real = PscAdapter::GetCatDuration();
	}
	AMS_DEBUG_TRACE(("is_mrdvr = %d, Duration = %ld \n", is_mrdvr, duration_real));

	return duration_real;
}

unsigned long PlayAdapter::GetCatLastViewedPosition()
{
	AMS_DEBUG_DEFINE_FUNC_INFO("PlayAdapter::GetCatLastViewedPosition");

	unsigned long last_viewed_position;

	if(is_mrdvr) {
		last_viewed_position = remote_pb_info.last_viewed_position;
	}
	else {
		last_viewed_position = PscAdapter::GetCatLastViewedPosition();
	}
	AMS_DEBUG_TRACE(("is_mrdvr = %d, LastViewedPosition = %ld \n", is_mrdvr, last_viewed_position));

	return last_viewed_position;
}

long PlayAdapter::GetCatRecordedPosition()
{
    AMS_DEBUG_DEFINE_FUNC_INFO("PlayAdapter::GetCatRecordedPosition");

    long recorded_time;
    AMS_REMOTE_CONTENT_LOGGING_DETAILS * pDetails = NULL;

    if(is_mrdvr)
    {
        pDetails = (AMS_REMOTE_CONTENT_LOGGING_DETAILS *) remote_pb_info.ex_content_logging_details;
        recorded_time = pDetails->details.mrdvr_content_details.recorded_time;
    }
    else
    {
        recorded_time = PscAdapter::GetCatRecordedPosition();
    }
    AMS_DEBUG_TRACE(("is_mrdvr = %d, recorded_time = %ld \n", is_mrdvr, recorded_time));

    return recorded_time;
}

#ifdef AMS_PLAYBACK_EXTENDED_EVENT
void PlayAdapter::GetServerDetail(char* data, unsigned char* data_len)
{
	AMS_DEBUG_DEFINE_FUNC_INFO("PlayAdapter::GetServerDetail");

	AMS_REMOTE_CONTENT_LOGGING_DETAILS * pDetails = NULL;

	if (is_mrdvr) {
		pDetails = (AMS_REMOTE_CONTENT_LOGGING_DETAILS *) remote_pb_info.ex_content_logging_details;
		AMS_Memcpy(data, pDetails->details.mrdvr_content_details.server_identifier, AMS_MAX_SERVER_ID_LENGTH);
		*data_len = (unsigned char) AMS_Strlen(data);
	}
	else {
		AMS_Sprintf(data, "%s", AMS_LOCAL_SERVER_IDENTIFIER);
		*data_len = (unsigned char) AMS_Strlen(AMS_LOCAL_SERVER_IDENTIFIER);
	}
	AMS_DEBUG_TRACE(("is_mrdvr = %d, ServerIdLength = %d, ServerId = %s \n", is_mrdvr, data_len, data));
}
#endif /* AMS_PLAYBACK_EXTENDED_EVENT */

#endif /* AMS_REMOTE_PB_LOGGING */

