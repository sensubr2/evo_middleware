#include <Framework\compactor.h>
#include <Framework\amsEvents.h>
#include <Framework\utils.h>
#include <Live\liveCompactor.h>

#include "opentv_sspfunc.h"
#include "amsDebug.h"
#include "liveData.h"
#include "outRecords.h"
#include "amsQueue.h"


//stolen from NZ TODO (avram)
/******************************************************
*
******************************************************/
void  LiveCompactor::WriteData(OutBufferBe &b)
{

	switch(recType_){
	case EV_FULL_LIVE_DVB:
		b << newLive_.GetNetwork()
			<< newLive_.GetTransponder()
			<< newLive_.GetService()
			<< newLive_.GetVideo() 
			<< newLive_.GetAudio()
			<< newLive_.GetData()
			<< newLive_.GetAppId()
			<< newLive_.GetProducerId()
			<< newLive_.GetVideoFlag();
		copyData();
		break;
	case EV_XPONDER_SVR:
		b << newLive_.GetTransponder()
			<< newLive_.GetService();
		copyData();
		break;
	case EV_TRACK_TAG:
		b  << newLive_.GetVideo() 
			<< newLive_.GetAudio()
			<< newLive_.GetData(); 
		copyData();
		break;
	case EV_VIDEO_TRACK:
		b << newLive_.GetVideo();
		copyData();
		break;
	case EV_AUDIO_TRACK:
		b  << newLive_.GetAudio();
		copyData();
		break;
	case EV_DATA_TRACK: 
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
	unsigned long status = 0;

	SetRecordType(NO_CHANGE);

	static const RecordType rec[]= {
		NO_CHANGE
		,EV_VIDEO_TRACK
		,EV_AUDIO_TRACK
		,EV_TRACK_TAG
		,EV_DATA_TRACK
		,EV_TRACK_TAG
		,EV_TRACK_TAG
		,EV_TRACK_TAG
		,EV_XPONDER_SVR
	};


	if (newLive_.GetVideo() != currLive_.GetVideo())                  status  = 0x01;
	if (newLive_.GetAudio() != currLive_.GetAudio())                  status |= 0x02;
	if (newLive_.GetData()  != currLive_.GetData())                   status |= 0x04;
	if ((newLive_.GetTransponder() != currLive_.GetTransponder()) ||  
		(newLive_.GetService()     != currLive_.GetService()))        status |= 0x08;
	if (newLive_.GetNetwork    ()  != currLive_.GetNetwork())         status |= 0x09;

	if (status > 0x08)
		SetRecordType(EV_FULL_LIVE_DVB);
	else 
		SetRecordType(rec[status]);

	return recType_;
}

/******************************************************
*
******************************************************/
void LiveCompactor::Store(const char *des)
{

	AMS_Debug(("AMS: In LiveCompactor::Store event = %d\n",des[0] ));
	recType_ = NO_CHANGE;
	unsigned short network = 0;
	evClass_ = 0;

	switch(des[0]){
	case PROGRAM_OPEN: 
		network = AmsQueue::GetInstance()->GetNetworkId();
		newLive_.SetProgram(network, SetShort(des + 3 ), SetShort(des + 7 ));
		break;
	case LIVE_OFF:
		currLive_.SetProgram(0,0,0);
		break;
	case STREAM_OPEN:
		if (SetLong(des + 1) == VIDEO_STREAM){
			newLive_.SetVideo((unsigned char)des[8]);
			newLive_.SetVideoFlag(1);
		}
		if (SetLong(des + 1) == AUDIO_STREAM)
			newLive_.SetAudio((unsigned char)des[8]);
		if (SetLong(des + 1) == DATA_STREAM)
			newLive_.SetData((unsigned char)des[8]);
		break;
	case STREAM_CLOSE:
		if (SetLong(des + 1) == VIDEO_STREAM){
			newLive_.SetVideo((unsigned short)INVALID_TRACK);
			newLive_.SetVideoFlag(0);
		}
		if (SetLong(des + 1) == AUDIO_STREAM)
			newLive_.SetAudio((unsigned short)INVALID_TRACK);
		if (SetLong(des + 1) == DATA_STREAM)
			newLive_.SetData((unsigned short)INVALID_TRACK);
		break;
	case SURFING:
		recType_ = EV_SURF;
		evClass_ = newLive_.GetDataClass();
		currLive_.SetProgram(0,0,0);
		break;
	case LIVE_TIMERTICK:
		evClass_ = newLive_.GetDataClass();
		recType_ = compare();
		break;
	case STANDBY_IN:
		evClass_ = newLive_.GetDataClass();
		recType_ = EV_STANDBY_IN;
		break;
	case STANDBY_OUT:
		evClass_ = newLive_.GetDataClass();
		recType_ = EV_STANDBY_OUT;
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
	lastDateTimeRec_ = 0;
}

