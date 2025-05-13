#include <play/inc/PlayAdapter.h>
#include <framework/inc/amsEvents.h>
#include <framework/inc/outBuffer.h>
#include <framework/inc/PscClient.h>
#include <amsportinglayer/inc/System.h>
#include <amsportinglayer/inc/Timer.h>
#include "amsQueue.h"
#include "amsDebug.h"
#include "configParams.h"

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
	
#ifdef DO_NOT_RESET_PDL_VALUES	
	char asset_id[XCATALOG_XTV_S_ASSET_ID_LEN];
	char group_id[XCATALOG_CONTENT_ID_MAX_LEN];
	char content_id[XCATALOG_CONTENT_ID_MAX_LEN];
	unsigned char asset_id_len = 0u, group_id_len = 0u, content_id_len = 0u; 
	AMS_Memset(asset_id, 0, sizeof(asset_id));
	AMS_Memset(group_id, 0, sizeof(group_id));
	AMS_Memset(content_id, 0, sizeof(content_id));
#endif
		
	SetXconnection(params->identifier);
	/*if(FindCatProgHandle(GetCatProgramId(params->identifier)) != X_OK) return;*/
    
	switch(params->reason){
	case E_XPVR_NOTIFY_START_PLAY:
		AMS_DEBUG_TRACE(("notify: E_XPVR_NOTIFY_START_PLAY = %d\n" , params->result.signed_val));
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
			break;		
#ifdef DO_NOT_RESET_PDL_VALUES
		case PB_PDL:
			asset_id_len = GetCatAssetIdLen();
			group_id_len = GetCatGroupIdLen();
			content_id_len = GetCatContentIdLen();
			GetCatAssetId(asset_id);
			GetGroupId(group_id);
			GetContentId(content_id);
			b.SetIdx(asset_id_len);
			b << (unsigned char)PLAY_START_PDL 
			<< asset_id_len
			<< asset_id
			<< GetCatOffset()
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
			break;
#ifdef DO_NOT_RESET_PDL_VALUES
		case PB_PDL:
			b.SetIdx(GetCatAssetIdLen());
			GetCatAssetId(asset_id);
			b << (unsigned char)SPEED_PDL 
			<< GetCatAssetIdLen()
			<< asset_id
			<< GetCatOffset()
			<< GetCatSpeed();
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
		AMS_DEBUG_TRACE(("notify: E_XPVR_NOTIFY_OFFSET = %d\n" , params->result.signed_val));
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
			break;
#ifdef DO_NOT_RESET_PDL_VALUES
		case PB_PDL:
		    b.SetIdx(GetCatAssetIdLen());
			GetCatAssetId(asset_id);
			b << (unsigned char)OFFSET_PDL 
			<< GetCatAssetIdLen()
			<< asset_id
			<< GetCatOffset()
			<< GetCatSpeed();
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
			b.SetIdx(GetCatAssetIdLen());
			GetCatAssetId(asset_id);
			b << (unsigned char)PLAY_EOF_PDL 
			<< GetCatAssetIdLen()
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
