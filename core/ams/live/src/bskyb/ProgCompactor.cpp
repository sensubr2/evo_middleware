#include <framework/inc/utils.h>
#include <live/bskyb/inc/ProgCompactor.h>
#include "amsDebug.h"
#include "amsQueue.h"

/************************************************
*
************************************************/
void ProgCompactor::WriteData(OutBufferBe &b)
{
	switch(recType_){
		case EV_FULL_LIVE_DVB:
			b << newProg_.GetNetwork()
				<< newProg_.GetTransponder()
				<< newProg_.GetService()
				<< newProg_.GetVideo() 
				<< newProg_.GetAudio()
				<< newProg_.GetData()
				<< newProg_.GetProducerId() //TODO check the order is right
				<< newProg_.GetAppId()
				<< newProg_.GetVideoFlag();
			copyData();
			break;
		case EV_XPONDER_SVR:
			b << newProg_.GetTransponder()
				<< newProg_.GetService();
			copyData();
			break;
		case EV_TRACK_TAG:
			b  << newProg_.GetVideo() 
				<< newProg_.GetAudio()
				<< newProg_.GetData(); 
			copyData();
			break;
		case EV_VIDEO_TRACK:
			b << newProg_.GetVideo();
			copyData();
			break;
		case EV_AUDIO_TRACK:
			b  << newProg_.GetAudio();
			copyData();
			break;
		case EV_DATA_TRACK: 
			b << newProg_.GetData();
			copyData();
			break;

		//PVR events:
		case EV_FULL_PLAYBACK_DVB:
			b << newProg_.GetServiceKey()
				<< newProg_.GetVideo() 
				<< newProg_.GetAudio()
				<< newProg_.GetData()
				<< newProg_.GetProducerId()
				<< newProg_.GetAppId()
				<< newProg_.GetVideoFlag()
				<< newProg_.GetRecordedTime()
				<< newProg_.GetSpeed();
			copyData();
		//TODO more pvr events
		default:
			break;
	}

}

/******************************************************
*
******************************************************/
RecordType ProgCompactor::compare()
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


	if (newProg_.GetVideo() != currProg_.GetVideo())                  status  = 0x01;
	if (newProg_.GetAudio() != currProg_.GetAudio())                  status |= 0x02;
	if (newProg_.GetData()  != currProg_.GetData())                   status |= 0x04;
	if ((newProg_.GetTransponder() != currProg_.GetTransponder()) ||  
		(newProg_.GetService()     != currProg_.GetService()))        status |= 0x08;
	if (newProg_.GetNetwork    ()  != currProg_.GetNetwork())         status |= 0x09;

	if (status > 0x08)
		SetRecordType(EV_FULL_LIVE_DVB);
	else 
		SetRecordType(rec[status]);

	return recType_;
}

/******************************************************
*
******************************************************/
void ProgCompactor::Store(const char *des)
{

	AMS_Debug(("AMS: In PvrCompactor::Store event = %d\n",des[0] ));
	recType_ = NO_CHANGE;
	unsigned short network = 0;
	evClass_ = 0;

	switch(des[0]){
	case PROGRAM_OPEN: 
		network = AmsQueue::GetInstance()->GetNetworkId();
		newProg_.SetProgram(network, SetShort(des + 3 ), SetShort(des + 7 ));
		break;
	case LIVE_OFF:
		currProg_.SetProgram(0,0,0);
		break;
	case STREAM_OPEN:
		if (SetLong(des + 1) == VIDEO_STREAM){
			newProg_.SetVideo((unsigned char)des[8]);
			newProg_.SetVideoFlag(1);
		}
		if (SetLong(des + 1) == AUDIO_STREAM)
			newProg_.SetAudio((unsigned char)des[8]);
		if (SetLong(des + 1) == DATA_STREAM)
			newProg_.SetData((unsigned char)des[8]);
		break;
	case STREAM_CLOSE:
		if (SetLong(des + 1) == VIDEO_STREAM){
			newProg_.SetVideo((unsigned short)INVALID_TRACK);
			newProg_.SetVideoFlag(0);
		}
		if (SetLong(des + 1) == AUDIO_STREAM)
			newProg_.SetAudio((unsigned short)INVALID_TRACK);
		if (SetLong(des + 1) == DATA_STREAM)
			newProg_.SetData((unsigned short)INVALID_TRACK);
		break;
	case SURFING:
		recType_ = EV_SURF;
		evClass_ = newProg_.GetDataClass();
		currProg_.SetProgram(0,0,0);
		break;
	case LIVE_TIMERTICK:
		evClass_ = newProg_.GetDataClass();
		recType_ = compare();
		break;
	case STANDBY_IN:
		evClass_ = newProg_.GetDataClass();
		recType_ = EV_STANDBY_IN;
		break;
	case STANDBY_OUT:
		evClass_ = newProg_.GetDataClass();
		recType_ = EV_STANDBY_OUT;
		break;
	case APP_START:
		recType_ = EV_PRODUCER_APP;
		evClass_ = newProg_.GetDataClass();
		currProg_.setProducerId(des[4]);
		currProg_.SetAppId(des[8]);
		break;
	default:
		break;
	}
}

/******************************************************
*
******************************************************/
void ProgCompactor::ResetData()
{
	currProg_.Reset();
	lastDateTimeRec_ = 0;
}

