#include "playCompactor.h"
#include "utils.h"
#include "amsDebug.h"

AMS_DEBUG_DEFINE_FILE_INFO("playCompactor.cpp");
/************************************************
*
************************************************/
void PlayCompactor::WriteData(OutBufferBe &b)
{
	AMS_DEBUG_DEFINE_FUNC_INFO("PlayCompactor::WriteData");

    switch(recType_)
	{
	case EV_PLAYBACK:
		AMS_DEBUG_TRACE((" SKY_NZ PlayCompactor: Write EV_PLAYBACK\n"));
		b  << newPlay_.GetChannelKey()
		   << newPlay_.GetRecordedTime()
		   << newPlay_.GetSpeed()
		   << newPlay_.GetReviewBufferFlag();
		copyData();
        break;
	case EV_END_PLAYBACK_FILE:
		AMS_DEBUG_TRACE((" SKY_NZ PlayCompactor: Write EV_END_PLAYBACK_FILE\n"));
		 b << newPlay_.GetChannelKey()
		   << newPlay_.GetRecordedTime()
		   << newPlay_.GetReviewBufferFlag();
		 copyData();
		 break;
	default:
		break;
	}
}

/******************************************************
*
******************************************************/
void PlayCompactor::Store(const char *des)
{
	AMS_DEBUG_DEFINE_FUNC_INFO("PlayCompactor::Store");

	SetEventClass(0);
	SetRecordType(NO_CHANGE);

	long RecordedTime = SetLong(des + 5);

	if (RecordedTime == 0){
		AMS_DEBUG_TRACE(("AMS: PlayCompactor ignore from this message - recorded time = 0\n"));
		return;
	}

	switch((des[0] & 0xff)){
		case PLAY_START:
		case SPEED:
		case OFFSET:
			newPlay_.SetChannelKey(SetShort(des + 3));
			newPlay_.SetRecordedTime(SetLong(des + 5));
			newPlay_.SetSpeed(SetLong(des + 9));
			newPlay_.SetReviewBufferFlag(des[13]);
			SetEventClass(newPlay_.GetDataClass());
			SetRecordType(compare());
			break;
		case PLAY_EOF:
			newPlay_.SetChannelKey(SetShort(des + 3));
			newPlay_.SetRecordedTime(SetLong(des + 5));
			newPlay_.SetReviewBufferFlag(des[9]);
			SetEventClass(newPlay_.GetDataClass());
			SetRecordType(EV_END_PLAYBACK_FILE);
			break;
		case PLAY_OFF:
			currPlay_.SetChannelKey(0);
			break;
		case PLAY_TIMERTICK:
			SetEventClass(newPlay_.GetDataClass());
			SetRecordType(compare());
			break;
		default:
			SetEventClass(0);
			break;
	}
}

/******************************************************
*
******************************************************/
void PlayCompactor::ResetData()
{
	AMS_DEBUG_DEFINE_FUNC_INFO("PlayCompactor::ResetData");

	currPlay_.Reset();
}

/******************************************************
*
******************************************************/
RecordType PlayCompactor::compare()
{

	if((newPlay_.GetChannelKey() != currPlay_.GetChannelKey())           ||
		(newPlay_.GetRecordedTime() != currPlay_.GetRecordedTime())       ||
		(newPlay_.GetSpeed() != currPlay_.GetSpeed())                     ||
		(newPlay_.GetReviewBufferFlag() != currPlay_.GetReviewBufferFlag()))
		return EV_PLAYBACK;

	return NO_CHANGE;
}

