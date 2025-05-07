#include <dvr/inc/DvrAdapter.h>
#include <framework/inc/amsEvents.h>
#include <framework/inc/outBuffer.h>
#include <framework/inc/PscClient.h>
#include "amsQueue.h"
#include "amsDebug.h"
#include "configParams.h"


class PscClient;
/****************************************************
*
****************************************************/
DvrAdapter::DvrAdapter()
{
	PscClient::GetInstance()->AddObserver(this);
	SetClientId(PscClient::GetClientId());
	OpenCatalog(E_XFILTER_RECORD_AND_MARKED_DELETED);
}

/****************************************************
*
****************************************************/
void DvrAdapter::ProcessNotification(unsigned short, void* payload)
{
	unsigned char buf[MAX_AMS_DESC_SIZE];
	OutBufferBe b(buf);
	XCLIENT_notifyParams* params = (XCLIENT_notifyParams*)payload;

	SetXconnection(0);
	
	/*if(FindCatProgHandle(params->identifier) != X_OK)
		return; */

	switch(params->reason){
		case E_XCATALOG_NOTIFY_PROGRAM_DELETED:
			AMS_Debug(("AMS : notify:E_XCATALOG_NOTIFY_PROGRAM_DELETED = %d\n" , params->identifier));
			if(FindCatProgHandle(GetCatProgramId(params->identifier)) != X_OK)
			break;
			SetLocatorEvent();
			b << (unsigned char)DELETE_PROG 
				<< GetCatChannelObjectId() 
				<< GetCatRecordedTime()
				<< GetCatChannelNetworkId()
				<< GetCatChannelStreamId();
			break;
		case E_XCATALOG_NOTIFY_PROGRAM_RECORD_STOP: 
			AMS_Debug(("AMS : notify:E_XCATALOG_NOTIFY_PROGRAM_RECORD_STOP = %d\n" , params->identifier));
			if(FindCatProgHandle(GetCatProgramId(params->identifier)) != X_OK)
			break;
			SetLocatorEvent();
			b << (unsigned char)RECORD
				<< GetCatChannelObjectId() 
				<< GetCatRecordedTime()
				<< IsReviewBuffer()
				<< GetCatChannelNetworkId()
				<< GetCatChannelStreamId();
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

