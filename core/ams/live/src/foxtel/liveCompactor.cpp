#include "compactor.h"
#include "amsEvents.h"
#include "utils.h"
#include "liveCompactor.h"
#include "opentv_sspfunc.h"
#include "amsDebug.h"
#include "liveData.h"
#include "outRecords.h"
#include "amsQueue.h"

AMS_DEBUG_DEFINE_FILE_INFO("liveCompactor.cpp");
/******************************************************
*
******************************************************/
void  LiveCompactor::WriteData(OutBufferBe &b)
{
	AMS_DEBUG_DEFINE_FUNC_INFO("LiveCompactor::WriteData");

	switch(recType_){
	case EV_CHANNEL:
		AMS_DEBUG_TRACE((" FOXTEL LiveCompactor: Write EV_CHANNEL\n"));
		b << newLive_.GetNetwork()
          << newLive_.GetTransponder()
		  << newLive_.GetService();
	case EV_STREAM_CHANGE:
		AMS_DEBUG_TRACE((" FOXTEL LiveCompactor: Write EV_STREAM_CHANGE\n"));
		b  << newLive_.GetVideo() 
		   << newLive_.GetAudio()
		   << newLive_.GetData(); 
		copyData();
		break;
	case EV_VIDEO:
		AMS_DEBUG_TRACE((" FOXTEL LiveCompactor: Write EV_VIDEO\n"));
		b << newLive_.GetVideo();
		copyData();
		break;
	case EV_AUDIO:
		AMS_DEBUG_TRACE((" FOXTEL LiveCompactor: Write EV_AUDIO\n"));
		b  << newLive_.GetAudio();
		copyData();
		break;
	case EV_DATA: 
		AMS_DEBUG_TRACE((" FOXTEL LiveCompactor: Write EV_DATA\n"));
		b << newLive_.GetData();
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
	AMS_DEBUG_DEFINE_FUNC_INFO("LiveCompactor::compare");

	size_t status = 0;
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

	if ((newLive_.GetNetwork()  != currLive_.GetNetwork()) ||
		(newLive_.GetTransponder() != currLive_.GetTransponder()) ||
		(newLive_.GetService() != currLive_.GetService()))
	{
		SetRecordType(EV_CHANNEL);
		return recType_;
	}
	
	if (newLive_.GetVideo() != currLive_.GetVideo())                  status  = 0x01;
	if (newLive_.GetAudio() != currLive_.GetAudio())                  status |= 0x02;
	if (newLive_.GetData()  != currLive_.GetData())                   status |= 0x04;
    
	   SetRecordType(rec[status]);
	return recType_;
}

/******************************************************
*
******************************************************/
void LiveCompactor::Store(const char *des)
{
	AMS_DEBUG_DEFINE_FUNC_INFO("LiveCompactor::Store");

	AMS_DEBUG_TRACE(("event %s\n", getAmsEventName((AmsEvent)des[0])));
	unsigned short network = 0;
	SetRecordType(NO_CHANGE);
	SetEventClass(0);

	switch(des[0])
	{
	case PROGRAM_OPEN: 
		network = AmsQueue::GetInstance()->GetNetworkId();
		newLive_.SetProgram(network,
							(unsigned short)(SetLong(des+1)),
							(unsigned short)(SetLong(des+5)));
		break;
	case LIVE_OFF:
		currLive_.SetProgram(0,0,0);
		break;
	case STREAM_OPEN:
		if (SetLong(des + 1) == VIDEO_STREAM){
			newLive_.SetVideo(SetLong(des+5));
		}
		if (SetLong(des + 1) == AUDIO_STREAM){
			newLive_.SetAudio(SetLong(des+5));
		}
		if (SetLong(des + 1) == DATA_STREAM){
			newLive_.SetData(SetLong(des+5));
		}
		break;
	case STREAM_CLOSE:
		if (SetLong(des + 1) == VIDEO_STREAM){
			newLive_.SetVideo(INVALID_TRACK);
		}
		if (SetLong(des + 1) == AUDIO_STREAM){
			newLive_.SetAudio(INVALID_TRACK);
		}
		if (SetLong(des + 1) == DATA_STREAM){
			newLive_.SetData(INVALID_TRACK);
		}
		break;
	case SURFING:
		recType_ = EV_SURF;
		SetEventClass(newLive_.GetDataClass());
		currLive_.SetProgram(0,0,0);
		break;
	case LIVE_TIMERTICK:
		SetEventClass(newLive_.GetDataClass());
		SetRecordType(compare());
		break;
	case STANDBY_IN:
		SetEventClass(newLive_.GetDataClass());
		SetRecordType(EV_STANDBYIN);
		break;
	case STANDBY_OUT:
		SetEventClass(newLive_.GetDataClass());
		SetRecordType(EV_STANDBYOUT);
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
	AMS_DEBUG_DEFINE_FUNC_INFO("LiveCompactor::ResetData");

	currLive_.Reset();
	lastDateTimeRec_ = 0;
}
