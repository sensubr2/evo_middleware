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
			AMS_DEBUG_TRACE((" DIRECTV PlayCompactor: Write EV_PLAYBACK\n"));
			b  << newPlay_.GetChannelObjectId()
			   << newPlay_.GetRecordedTime()
			   << newPlay_.GetSpeed()
			   << newPlay_.GetReviewBufferFlag();
			copyData();
         break;
		case EV_END_PLAYBACK_FILE:
			AMS_DEBUG_TRACE((" DIRECTV PlayCompactor: Write EV_END_PLAYBACK_FILE\n"));
			 b << newPlay_.GetChannelObjectId()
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


	switch((des[0] & 0xff)){
		case PLAY_START:
		case SPEED:
		case OFFSET:
			newPlay_.SetChannelObjectId(SetLong(des + 1));
			newPlay_.SetRecordedTime(SetLong(des + 5));
			newPlay_.SetSpeed(SetLong(des + 9));
			newPlay_.SetReviewBufferFlag(des[13]);
			SetEventClass(newPlay_.GetDataClass());
			SetRecordType(EV_PLAYBACK);
			break;
		case PLAY_EOF:
			newPlay_.SetChannelObjectId(SetLong(des + 1));
			newPlay_.SetRecordedTime(SetLong(des + 5));
			newPlay_.SetReviewBufferFlag(des[9]);
			SetEventClass(newPlay_.GetDataClass());
			SetRecordType(EV_END_PLAYBACK_FILE);
			break;
		case PLAY_OFF:
			currPlay_.SetChannelObjectId(0);
			break;
		case PLAY_TIMERTICK:
			SetEventClass(newPlay_.GetDataClass());
			SetRecordType(EV_PLAYBACK);
			break;
		case PLAY_SUSPECTED_TIMERTICK:
			break;
		default:
			SetEventClass(0);
			break;
	}
    
	
	writeToCompBuff((des[0] & 0xff));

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
	return NO_CHANGE; /* no warn. ONLY!!! */
}

/******************************************************
*
******************************************************/
void PlayCompactor::writeToCompBuff(unsigned char ev)
{
	AMS_DEBUG_DEFINE_FUNC_INFO("PlayCompactor::writeToCompBuff");
	unsigned char tBuff[LARGEST_RECORD];	
	OutBufferBe b(tBuff);
	static unsigned long lastTimeStamp = 0;
	short len = 0;

	IsCompBufReadyToWrite_ = false;

	
	switch(ev){
	case PLAY_START:
		lastTimeStamp = GetTimeStamp();
		compBuff_->ResetBuff();
		b << (unsigned char)DATE_TIME             
		  << lastTimeStamp;

		AMS_DEBUG_TRACE((" DIRECTV writeToCompBuff: PLAY_START write DATE_TIME time=%d\n",lastTimeStamp ));
		break;
	case PLAY_TIMERTICK:
		if (compBuff_->GetLen()> 0)
		{
			IsCompBufReadyToWrite_ = true;
		}
		
		break;
	case PLAY_SUSPECTED_TIMERTICK:
		b << (unsigned char)EV_PLAYBACK
		<< (unsigned short)(GetTimeStamp() - lastTimeStamp)
		<< newPlay_.GetChannelObjectId()
		<< newPlay_.GetRecordedTime()
		<< newPlay_.GetSpeed()
		<< newPlay_.GetReviewBufferFlag();
		AMS_DEBUG_TRACE((" DIRECTV writeToCompBuff: write EV_PLAYBACKe Channel=%d speed=%d\n",newPlay_.GetChannelObjectId(),newPlay_.GetSpeed() ));
		break;
	default:
		break;
	}

	len = b.GetBufLength();
	if (len)
	{
		compBuff_->CopyDataToBuff(tBuff, len);
		AMS_DEBUG_TRACE((" DIRECTV writeToCompBuff: record len= %d, buffeer size=%d\n", len, compBuff_->GetLen()));
	}

}

