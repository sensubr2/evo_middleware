#include <framework/inc/utils.h>
#include <live/inc/liveCompactor.h>
#include "amsDebug.h"
AMS_DEBUG_DEFINE_FILE_INFO("liveCompactor.cpp");
/************************************************
*
************************************************/
void LiveCompactor::WriteData(OutBufferBe &b)
{
	AMS_DEBUG_DEFINE_FUNC_INFO("LiveCompactor::WriteData");	
	switch(recType_){
	case EV_CHANNEL:
		AMS_DEBUG_TRACE((" DOGANXTV LiveCompactor: Write EV_CHANNEL\n"));
        b  << newLive_.GetNetworkId()
		   << newLive_.GetTransponderId()
		   << newLive_.GetServiceId()
		   << (unsigned short)newLive_.GetVideo() 
		   << (unsigned short)newLive_.GetAudio()
		   << (unsigned short)newLive_.GetData(); 
		copyData();
		break;
	case EV_STREAM_CHANGE:
		AMS_DEBUG_TRACE((" DOGANXTV LiveCompactor: Write EV_STREAM_CHANGE\n"));
		b  << (unsigned short)newLive_.GetVideo() 
		   << (unsigned short)newLive_.GetAudio()
		   << (unsigned short)newLive_.GetData(); 
		copyData();
		break;
	case EV_VIDEO:
		AMS_DEBUG_TRACE((" DOGANXTV LiveCompactor: Write EV_VIDEO\n"));
		b << (unsigned short)newLive_.GetVideo();
		copyData();
		break;
	case EV_AUDIO:
		AMS_DEBUG_TRACE((" DOGANXTV LiveCompactor: Write EV_AUDIO\n"));
		b  << (unsigned short)newLive_.GetAudio();
		copyData();
		break;
	case EV_DATA: 
		AMS_DEBUG_TRACE((" DOGANXTV LiveCompactor: Write EV_DATA\n"));
		b << (unsigned short)newLive_.GetData();
		copyData();
		break;
	default:
		break;
	}
}

/******************************************************
*
******************************************************/
RecordType LiveCompactor::compare()
{
	int status = 0;
    static const RecordType rec[]= {
		NO_CHANGE
			,EV_VIDEO
			,EV_AUDIO
			,EV_STREAM_CHANGE
			,EV_DATA
			,EV_STREAM_CHANGE
			,EV_STREAM_CHANGE
			,EV_STREAM_CHANGE		
	};

	if ((newLive_.GetNetworkId()  != currLive_.GetNetworkId()) ||
		(newLive_.GetTransponderId() != currLive_.GetTransponderId()) ||
		(newLive_.GetServiceId() != currLive_.GetServiceId()))
	{
		SetRecordType(EV_CHANNEL);
		return recType_;
	}

    if (newLive_.GetVideo() != currLive_.GetVideo())      status  = 0x01;
	if (newLive_.GetAudio() != currLive_.GetAudio())      status |= 0x02;
	if (newLive_.GetData()  != currLive_.GetData())       status |= 0x04;
	
	SetRecordType(rec[status]);

    return recType_;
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
		newLive_.SetNetworkId(SetLong(des + 1));
		newLive_.SetTransponderId(SetLong(des + 5));
		newLive_.SetServiceId(SetLong(des + 9));
		break;
	case LIVE_OFF:
		currLive_.SetServiceId(0);
		break;
	case STREAM_OPEN:
		if (des[1] == 'V')
			newLive_.SetVideo(SetShort(des + 2));
		if (des[1] == 'A')
			newLive_.SetAudio(SetShort(des + 2));
		if (des[1] == 'D')
			newLive_.SetData(SetShort(des + 2));
		break;
	case STREAM_CLOSE:
		if (des[1] == 'V')
			newLive_.SetVideo((unsigned short)INVALID_TRACK);
		if (des[1] == 'A')
			newLive_.SetAudio((unsigned short)INVALID_TRACK);
		if (des[1] == 'D')
			newLive_.SetData((unsigned short)INVALID_TRACK);
		break;
	case STANDBY_IN:
		SetEventClass(newLive_.GetDataClass());
		SetRecordType(EV_STANDBYIN);
		currLive_.SetServiceId(0);
		break;
	case STANDBY_OUT:
		SetEventClass(newLive_.GetDataClass());
		SetRecordType(EV_STANDBYOUT);
		break;
	case SURFING:
		SetEventClass(newLive_.GetDataClass());
		SetRecordType(EV_SURF);
		currLive_.SetServiceId(0);
		break;
	case LIVE_TIMERTICK:
		SetEventClass(newLive_.GetDataClass());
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
	currLive_.Reset();
}




