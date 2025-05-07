#include <play/inc/playCompactor.h>
#include <framework/inc/utils.h>
#include "amsDebug.h"

AMS_DEBUG_DEFINE_FILE_INFO("playCompactor.cpp");
/************************************************
*
************************************************/
void PlayCompactor::WriteData(OutBufferBe &b)
{
	AMS_DEBUG_DEFINE_FUNC_INFO("PlayCompactor::WriteData");
    switch(recType_){
		case EV_PLAYBACK:
			AMS_DEBUG_TRACE((" HOT PlayCompactor: Write EV_PLAYBACK\n"));
			b  << newPlay_.GetChanneKey()
			   << newPlay_.GetRecordedTime()
			   << newPlay_.GetSpeed()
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
//RecordType PlayCompactor::compare()
//{
//	if ((currPlay_.GetChanneKey()        == newPlay_.GetChanneKey()) &&
//	    (currPlay_.GetRecordedTime()     == newPlay_.GetRecordedTime()) &&
//	    (currPlay_.GetSpeed()            == newPlay_.GetSpeed()) && 
//		(currPlay_.GetReviewBufferFlag() == newPlay_.GetReviewBufferFlag())) 
//		
//		return NO_CHANGE;
//
//	return EV_PLAYBACK;
//}

/******************************************************
*
******************************************************/
void PlayCompactor::Store(const char *des)
{
	SetEventClass(0);
	SetRecordType(NO_CHANGE);

	switch((des[0] & 0xff)){
		case PLAY_START:
		case SPEED:
		case OFFSET:
			newPlay_.SetChannelKey(SetShort(des + 3));
			newPlay_.SetRecordedTime(SetLong(des + 5));
			newPlay_.SetSpeed(SetLong(des + 9));
			newPlay_.SetReviewBufferFlag(des[13]);
			SetEventClass(newPlay_.GetDataClass());
			SetRecordType(EV_PLAYBACK);
			break;
		case PLAY_OFF:
			currPlay_.SetChannelKey(0);
			break;
		case PLAY_TIMERTICK:
			SetEventClass(newPlay_.GetDataClass());
			SetRecordType(EV_PLAYBACK);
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
	currPlay_.Reset();
}

/******************************************************
*
******************************************************/
RecordType PlayCompactor::compare()
{

}


