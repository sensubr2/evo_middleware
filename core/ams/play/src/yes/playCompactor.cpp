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
			AMS_DEBUG_TRACE((" YES PlayCompactor: Write EV_PLAYBACK\n"));
			b	<< (short)newPlay_.GetNetwork()
				<< (char)newPlay_.GetStream()
				<< newPlay_.GetChannelObjectId()
				<< newPlay_.GetRecordedTime()
				<< newPlay_.GetSpeed()
				<< newPlay_.GetReviewBufferFlag(); /* Hmm... check size (2 or 4 byte) and the order of write */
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
	SetEventClass(0);
	SetRecordType(NO_CHANGE);

	switch((des[0] & 0xff)){
		case PLAY_OPEN_IMMEDIATE:
		case SPEED:
		case OFFSET:
			newPlay_.SetChannelObjectId(SetLong(des + 1));
			newPlay_.SetRecordedTime(SetLong(des + 5));
			newPlay_.SetSpeed(SetLong(des + 9));
			newPlay_.SetReviewBufferFlag(des[13]);
			newPlay_.SetNetwork(SetLong(des + 14));
			newPlay_.SetStream(SetLong(des + 18));
			SetEventClass(newPlay_.GetDataClass());
			SetRecordType(EV_PLAYBACK);
			break;
		case PLAY_OFF:
			currPlay_.SetChannelObjectId(0);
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


