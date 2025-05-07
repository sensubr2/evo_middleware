#include <live/inc/liveCompactor.h>
#include <framework/inc/utils.h>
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
		AMS_DEBUG_TRACE((" DIRECTV LiveCompactor: Write EV_CHANNEL\n"));
        b << newLive_.GetChannelObject();
	case EV_STREAM_CHANGE:
		AMS_DEBUG_TRACE((" DIRECTV LiveCompactor: Write EV_STREAM_CHANGE\n"));
		b  << newLive_.GetVideo() 
		   << newLive_.GetAudio()
		   << newLive_.GetData(); 
		copyData();
		break;
	case EV_VIDEO:
		AMS_DEBUG_TRACE((" DIRECTV LiveCompactor: Write EV_VIDEO\n"));
		b << newLive_.GetVideo();
		copyData();
		break;
	case EV_AUDIO:
		AMS_DEBUG_TRACE((" DIRECTV LiveCompactor: Write EV_AUDIO\n"));
		b  << newLive_.GetAudio();
		copyData();
		break;
	case EV_DATA: 
		AMS_DEBUG_TRACE((" DIRECTV LiveCompactor: Write EV_DATA\n"));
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
	unsigned int status = 0;
	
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

	if (newLive_.GetChannelObject()  != currLive_.GetChannelObject()){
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
		newLive_.SetChannelObject(SetLong(des + 1 ));
		break;
	case LIVE_OFF:
		currLive_.SetChannelObject(0);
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
		currLive_.SetChannelObject(0);
		break;
	case STANDBY_OUT:
		SetEventClass(newLive_.GetDataClass());
		SetRecordType(EV_STANDBYOUT);
		break;
	case SURFING:
		SetEventClass(newLive_.GetDataClass());
		SetRecordType(EV_SURF);
		currLive_.SetChannelObject(0);
		break;
	case LIVE_TIMERTICK:
		SetEventClass(newLive_.GetDataClass());
	    compare();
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

