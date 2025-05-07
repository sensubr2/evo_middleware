#include "DvrAdapter.h"
#include "amsEvents.h"
#include "outBuffer.h"
#include "PscClient.h"
#include "amsQueue.h"
#include "amsDebug.h"
#include "configParams.h"

AMS_DEBUG_DEFINE_FILE_INFO("DvrAdapter.cpp");
/****************************************************
*
****************************************************/
class PscClient;
/****************************************************
*
****************************************************/
DvrAdapter::DvrAdapter()
{
	AMS_DEBUG_DEFINE_FUNC_INFO("DvrAdapter::DvrAdapter");

	PscClient::GetInstance()->AddObserver(this);
	SetClientId(PscClient::GetClientId());
#ifndef FEATURE_USB_XTVLITE  
	OpenCatalog(E_XFILTER_RECORD_AND_MARKED_DELETED);
#endif
}

/****************************************************
*
****************************************************/
void DvrAdapter::ProcessNotification(unsigned short, void* payload)
{
	AMS_DEBUG_DEFINE_FUNC_INFO("DvrAdapter::ProcessNotification");

	unsigned char buf[MAX_AMS_DESC_SIZE];
	OutBufferBe b(buf);
	XCLIENT_notifyParams* params = (XCLIENT_notifyParams*)payload;
	XPROGRAM_ID progId = 0;
	SetXconnection(0);
	XSTATUS rc = X_OK;

	if (params->reason==E_XPVR_NOTIFY_START_REVIEW_BUFFER_RECORD){
		progId=GetCatProgramId(params->identifier);
		rc = FindCatProgHandle(progId) ;
		rc =(progId==0);
	}
	else
	{	/* If new DVR event has to be added, add the new event also in the IsAMSDVREvent */
		rc =IsAMSDVREvent(params->reason);
		if(rc == X_OK)
		{
			rc = FindCatProgHandle(params->identifier) ;
			progId = params->identifier;
			if(IsXadsEvent() == 1)
			{
				rc = X_ERROR;
			}
		}
	}

	if( rc != X_OK )
	{
		return; 
	}
	
	/* if BDL record ? */
	if( IsRecordBDL() )
	{
		FreeProgramHandle();
		return; 
	}
	
#ifdef AMS_DEBUG
	if (params->reason!=362) AMS_DEBUG_TRACE(("notify found Prog handle. ProgId= %d, reason = %d\n",progId ,params->reason));
#endif

	long startTime=-1;
	long endTime=-1;
	switch(params->reason)
	{
	case E_XCATALOG_NOTIFY_PROGRAM_DELETED:
		AMS_DEBUG_TRACE(("notify: E_XCATALOG_NOTIFY_PROGRAM_DELETED identifier= %d , recordedTime =%d, is RB=%d\n" , 
			params->identifier, GetCatRecordedTime(), IsReviewBuffer() ));
		SetLocatorEvent();
		b << (unsigned char)DELETE_PROG 
			<< GetCatChannelObjectId() 
			<< GetCatRecordedTime()
			<< progId
			<< IsReviewBuffer()
			<< GetCatChannelNetworkId()
 			<< GetCatChannelStreamId()
			<< GetBookingType();
		break;
	case E_XPVR_NOTIFY_START_REVIEW_BUFFER_RECORD:
		getStartEndRecordTime(&startTime, &endTime);
		AMS_DEBUG_TRACE(("notify: E_XPVR_NOTIFY_START_REVIEW_BUFFER_RECORD identifier = %d\n" , progId));
		AMS_DEBUG_TRACE(("recordedTime =%d, startTime =%d, endTime =%d, duration =%d\n" , GetCatRecordedTime(),startTime, endTime, GetCatDuration() ));
		SetLocatorEvent();
		b << (unsigned char)RB_RECORDING_START
			<<GetCatChannelObjectId()
			<<progId
			<<startTime //this value isn't used. TODO
			<<GetCatDuration()
			<< GetCatChannelNetworkId()
 			<< GetCatChannelStreamId()
			<< GetBookingType();
		break;
	case E_XCATALOG_NOTIFY_PROGRAM_RECORD_START:
		getStartEndRecordTime(&startTime, &endTime);
		AMS_DEBUG_TRACE(("notify: E_XCATALOG_NOTIFY_PROGRAM_RECORD_START identifier = %d\n", progId));
		AMS_DEBUG_TRACE(("recordedTime =%d, startTime =%d, endTime =%d, duration =%d\n" ,GetCatRecordedTime(),startTime, endTime, GetCatDuration() ));
		SetLocatorEvent();
		b << (unsigned char)RECORDING_START
			<<GetCatChannelObjectId()
			<<progId
			<<startTime //this value isn't used. TODO
			<<GetCatDuration()
			<<IsReviewBuffer()
			<< GetCatChannelNetworkId()
 			<< GetCatChannelStreamId()
			<< GetBookingType();
		break;
	case E_XPVR_NOTIFY_STOP_REVIEW_BUFFER_RECORD:
		getStartEndRecordTime(&startTime, &endTime);
		AMS_DEBUG_TRACE(("notify: E_XPVR_NOTIFY_STOP_REVIEW_BUFFER_RECORD identifier= %d\n", progId));
		AMS_DEBUG_TRACE(("startTime= %d, endtime= %d, duration= %d, isReviewBuffer= %d\n" , startTime, endTime, GetCatDuration(), IsReviewBuffer() ));
		break;
	case E_XCATALOG_NOTIFY_PROGRAM_RECORD_STOP: 
		AMS_DEBUG_TRACE(("notify: E_XCATALOG_NOTIFY_PROGRAM_RECORD_STOP = %d\n" , params->identifier));
		getStartEndRecordTime(&startTime, &endTime);
		SetLocatorEvent();
		b << (unsigned char)RECORDING_STOP
			<< GetCatChannelObjectId() 
			<< progId
			<< startTime
			<< endTime
			<< GetCatDuration()
			<< IsReviewBuffer()
			<< GetCatChannelNetworkId()
 			<< GetCatChannelStreamId()
			<< GetBookingType();
		break;
	case E_XPVR_NOTIFY_RB_EVENT_CUT_AND_SAVED:
		getStartEndRecordTime(&startTime, &endTime);
		AMS_DEBUG_TRACE(("notify: E_XPVR_NOTIFY_RB_EVENT_CUT_AND_SAVED identifier= %d\n", progId ));
		AMS_DEBUG_TRACE(("startTime = %d, endtime = %d, duration = %d\n" ,startTime, endTime, GetCatDuration()));
		SetLocatorEvent();
		b << (unsigned char)CUT_AND_SAVE 
			<< GetCatChannelObjectId() 
			<< progId
			<< startTime
			<< endTime
			<< GetCatDuration()
			<< GetCatChannelNetworkId()
 			<< GetCatChannelStreamId()
			<< GetBookingType();
		break;
	case  E_XCATALOG_NOTIFY_PROGRAM_ADDED:
		AMS_DEBUG_TRACE(("notify: E_XCATALOG_NOTIFY_PROGRAM_ADDED identifier= %d , recordedTime =%d, is RB=%d\n" , 
			params->identifier, GetCatRecordedTime(), IsReviewBuffer() ));
		SetLocatorEvent();
		b << (unsigned char)BOOKING 
			<< GetCatChannelObjectId() 
			<< GetCatProgStartTime()
			<< GetCatChannelNetworkId()
			<< GetCatChannelStreamId()
			<< GetBookingType();
		break;
	default:
		break;
	}

	FreeProgramHandle();

	if (b.GetBufLength() == 0)
	{
		return;
	}
	AmsQueue::GetInstance()->PostPayload(buf,b.GetBufLength());
}

/******************************************************
*
******************************************************/
XSTATUS DvrAdapter::IsAMSDVREvent(XULONG reason)
{
	AMS_DEBUG_DEFINE_FUNC_INFO("DvrAdapter::IsAMSEvent");
	XSTATUS rc=X_OK;
	switch(reason)
	{
		case E_XCATALOG_NOTIFY_PROGRAM_DELETED:
		case E_XCATALOG_NOTIFY_PROGRAM_RECORD_START:
		case E_XCATALOG_NOTIFY_PROGRAM_RECORD_STOP:
		case E_XPVR_NOTIFY_STOP_REVIEW_BUFFER_RECORD:
		case E_XPVR_NOTIFY_RB_EVENT_CUT_AND_SAVED:
		case E_XCATALOG_NOTIFY_PROGRAM_ADDED:

				rc=X_OK; 
				break;
		default:
				rc = X_ERROR;
			break;
	}

	if (rc != X_OK )
		return rc;

	return rc;
}

XSTATUS DvrAdapter::getStartEndRecordTime(long* startTime, long* endTime)
{
	AMS_DEBUG_DEFINE_FUNC_INFO("DvrAdapter::getStartEndRecordTime");

	XSTATUS rc = X_OK;
	XTIME start;
	XTIME end;
	rc = XPVR_GetProgramStartEndRecordTime(progId_, &start, &end); 
	AMS_DEBUG_TRACE(("XPVR_GetProgramStartEndRecordTime.ProgId=%d,  return code= %d",progId_ ,rc));
	AMS_DEBUG_TRACE(("start= %d, endTime= %d\n",start.time , end.time));
	*startTime=start.time;
	*endTime=end.time;
	return rc;
}

void DvrAdapter::ProcessNotification(unsigned short message)
{
	if(message == INIT_PVR){
		OpenCatalog(E_XFILTER_RECORD_AND_MARKED_DELETED);
	}
}