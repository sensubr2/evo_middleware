#include <framework/inc/utils.h>
#include <live/inc/liveCompactor.h>
#include "amsDebug.h"


/************************************************
*
************************************************/
void LiveCompactor::WriteData(OutBufferBe &b)
{
	b.SetIdx(6);
	switch(recType_){
	case EV_CHANNEL:
		{
	        b  << newLive_.GetTransportStreamId()
			   << newLive_.GetNetworkId()
			   << newLive_.GetServiceId()
			   << newLive_.GetComponentTag()
			   << newLive_.GetSrcAddressType()
			   << (char*)newLive_.GetSrcAddress()
			   << newLive_.GetDestAddressType()
			   << (char*)newLive_.GetDestAddress();
    copyData();
		}
	default:
		break;
	}
}

/******************************************************
*
******************************************************/
RecordType LiveCompactor::compare()
{
	//Compare if the last Tune event is identical
	if ((newLive_.GetTransportStreamId() == currLive_.GetTransportStreamId()) &&
		(newLive_.GetNetworkId() == currLive_.GetNetworkId()) &&
		(newLive_.GetServiceId() == currLive_.GetServiceId()) &&
		(newLive_.GetComponentTag() == currLive_.GetComponentTag()) &&
		(newLive_.GetSrcAddressType() == currLive_.GetSrcAddressType()) &&
		(newLive_.GetDestAddressType() == currLive_.GetDestAddressType()) &&
		(strncmp((const char*)newLive_.GetSrcAddress(),(const char*)currLive_.GetSrcAddress(),6)==0) &&
		(strncmp((const char*)newLive_.GetDestAddress(),(const char*)currLive_.GetDestAddress(),6)==0)) 
	{ 
		//Same as before
		SetRecordType(NO_CHANGE);
		return NO_CHANGE;
	}
	else 
	{ 
		//New tunning
		SetEventClass(newLive_.GetDataClass());
	SetRecordType(EV_CHANNEL);   
		return EV_CHANNEL;
	}
}

/******************************************************
*
******************************************************/
void LiveCompactor::Store(const char *des)
{
	SetEventClass(0);
	SetRecordType(NO_CHANGE);

	switch((des[0] & 0xff)){
	case PROGRAM_OPEN: 
		newLive_.SetTransportStreamId(SetShort(des + 2));
		newLive_.SetNetworkId(SetShort(des + 4 ));
		newLive_.SetServiceId(SetShort(des + 6));
		newLive_.SetComponentTag(des[8]);
		newLive_.SetSrcAddressType(des[9]);
		newLive_.SetSrcAddress(((char*)des + 10));
		newLive_.SetDestAddressType(des[16]);
		newLive_.SetDestAddress((char*)des + 17);
		break;
	case LIVE_OFF:
		newLive_.SetServiceId(0);
		newLive_.SetNetworkId(0);
		newLive_.SetTransportStreamId(0);
		break;
	case STANDBY_IN:
		SetEventClass(newLive_.GetDataClass());
		SetRecordType(EV_STANDBY_IN);
		newLive_.SetServiceId(0);
		newLive_.SetNetworkId(0);
		newLive_.SetTransportStreamId(0);
		break;
	case STANDBY_OUT:
		SetEventClass(newLive_.GetDataClass());
		SetRecordType(EV_STANDBY_OUT);
		break;
	case SURFING:
		SetEventClass(newLive_.GetDataClass());
		SetRecordType(EV_SURF);
		currLive_.SetServiceId(0);
		currLive_.SetNetworkId(0);
		currLive_.SetTransportStreamId(0);
		break;
	case LIVE_TIMERTICK:
		SetRecordType(compare());
		break;
	default:
		break;
	}
}

/******************************************************
*
******************************************************/
void LiveCompactor::ResetData()
{
}




