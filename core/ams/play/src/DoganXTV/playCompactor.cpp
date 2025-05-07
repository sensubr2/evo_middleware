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
    switch( recType_ )
	{
		case EV_PLAYBACK:
			AMS_DEBUG_TRACE((" DOGANXTV PlayCompactor: Write EV_PLAYBACK\n"));
			b	<< newPlay_.GetNetwork()
				<< newPlay_.GetStream()
				<< newPlay_.GetChannelObjectId()
				<< newPlay_.GetRecordedTime()
				<< newPlay_.GetSpeed()
				<< newPlay_.GetReviewBufferFlag();
			copyData();
			break;
		case EV_END_PLAYBACK_FILE:
			AMS_DEBUG_TRACE((" DOGANXTV PlayCompactor: Write EV_END_PLAYBACK_FILE\n"));
			b	<< newPlay_.GetNetwork()
				<< newPlay_.GetStream()
				<< newPlay_.GetChannelObjectId()
				<< newPlay_.GetRecordedTime()
				<< newPlay_.GetReviewBufferFlag();
			copyData();
			break;
		case EV_PLAYBACK_PDL:
			AMS_DEBUG_TRACE((" DOGANXTV PlayCompactor: Write EV_PLAYBACK_PDL\n"));
			b.SetIdx(newPlay_.GetAssetIdLen());
			b	<< newPlay_.GetAssetIdLen()
				<< newPlay_.GetAssetId()
				<< newPlay_.GetOffset()
				<< newPlay_.GetSpeed();
			copyData();
			break;
		case EV_END_PLAYBACK_PDL:
			AMS_DEBUG_TRACE((" DOGANXTV PlayCompactor: Write EV_END_PLAYBACK_PDL\n"));
			b.SetIdx(newPlay_.GetAssetIdLen());
			b	<< newPlay_.GetAssetIdLen()
				<< newPlay_.GetAssetId()
				<< newPlay_.GetOffset();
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
	char assetIdLen;

	switch((des[0] & 0xff)){
		case PLAY_START:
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
		case PLAY_EOF:
			if((currPlay_.GetSpeed()==0)&&(currPlay_.GetReviewBufferFlag()))
					break;
			newPlay_.SetChannelObjectId(SetLong(des + 1));
			newPlay_.SetRecordedTime(SetLong(des + 5));
			newPlay_.SetReviewBufferFlag(des[9]);
			newPlay_.SetNetwork(SetLong(des + 10));
			newPlay_.SetStream(SetLong(des + 14));
			SetEventClass(newPlay_.GetDataClass());
			SetRecordType(EV_END_PLAYBACK_FILE);
			break;
		case PLAY_OFF:
			currPlay_.SetChannelObjectId(0);
			break;
		case PLAY_TIMERTICK:
			//SetEventClass(newPlay_.GetDataClass());
			//SetRecordType(EV_PLAYBACK);
			break;
		case PLAY_START_PDL:
		case SPEED_PDL:
		case OFFSET_PDL:
			assetIdLen = des[1];
			newPlay_.SetAssetId(des + 2, assetIdLen);
			des+= (2 + assetIdLen);
			newPlay_.SetOffset(SetLong(des));
			newPlay_.SetSpeed(SetLong(des + 4));
			SetEventClass(4096); //the 13th bit
			SetRecordType(EV_PLAYBACK_PDL);
			break;
		case PLAY_EOF_PDL:
			assetIdLen = des[1];
			newPlay_.SetAssetId(des + 2, assetIdLen);
			des+= (2 + assetIdLen);
			newPlay_.SetOffset(SetLong(des));
			SetEventClass(4096); //the 13th bit
			SetRecordType(EV_END_PLAYBACK_PDL);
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
	return NO_CHANGE; /* no warn. ONLY!!! */
}


