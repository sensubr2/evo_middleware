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
#ifndef AMS_PLAYBACK_EXTENDED_EVENT
		case EV_PLAYBACK:
			AMS_DEBUG_TRACE((" DBS PlayCompactor: Write EV_PLAYBACK\n"));
			b	<< newPlay_.GetNetwork()
			<< newPlay_.GetStream()
			<< newPlay_.GetChannelObjectId()
			<< newPlay_.GetRecordedTime()
			<< newPlay_.GetSpeed()
			<< newPlay_.GetReviewBufferFlag();
			copyData();
			break;
		case EV_PLAYBACK_PDL:
			b.SetIdx(newPlay_.GetAssetIdLen());
			b	<< newPlay_.GetAssetIdLen()
				<< newPlay_.GetAssetId()
				<< newPlay_.GetOffset()
				<< newPlay_.GetSpeed();
			copyData();
			break;
#endif /* AMS_PLAYBACK_EXTENDED_EVENT */
		case EV_STOP_PLAYBACK_PDL:
			AMS_DEBUG_TRACE((" DBS PlayCompactor: Write EV_STOP_PLAYBACK_PDL\n"));
			b.SetIdx(newPlay_.GetAssetIdLen());
			b	<< newPlay_.GetAssetIdLen()
				<< newPlay_.GetAssetId()
				<< newPlay_.GetStartOffset()
				<< newPlay_.GetEndOffset()
				<< newPlay_.GetDuration();
			copyData();
			break;
		case EV_END_PLAYBACK_PDL:
			b.SetIdx(newPlay_.GetAssetIdLen());
			b	<< newPlay_.GetAssetIdLen()
				<< newPlay_.GetAssetId()
				<< newPlay_.GetOffset();
			copyData();
			break;
#ifdef AMS_PLAYBACK_EXTENDED_EVENT
		case EV_PLAYBACK_EX:
			AMS_DEBUG_TRACE((" DBS PlayCompactor: Write EV_PLAYBACK_EX\n"));
			b	<< newPlay_.GetNetwork()
				<< newPlay_.GetStream()
				<< newPlay_.GetChannelObjectId()
				<< newPlay_.GetRecordedTime()
				<< newPlay_.GetSpeed()
				<< newPlay_.GetReviewBufferFlag();
			b.SetIdx(newPlay_.GetServerIdLen());
			b 	<< newPlay_.GetServerIdLen()
				<< newPlay_.GetServerId();
			copyData();
			break;
		case EV_PLAYBACK_PDL_EX:
			AMS_DEBUG_TRACE((" DBS PlayCompactor: Write EV_PLAYBACK_PDL_EX\n"));
			b.SetIdx(newPlay_.GetAssetIdLen());
			b	<< newPlay_.GetAssetIdLen()
				<< newPlay_.GetAssetId()
				<< newPlay_.GetOffset()
				<< newPlay_.GetSpeed();
			b.SetIdx(newPlay_.GetServerIdLen());
			b 	<< newPlay_.GetServerIdLen()
				<< newPlay_.GetServerId();
			copyData();
			break;
#endif
		default:
			break;
	}
}

/******************************************************
*
******************************************************/
void PlayCompactor::Store(const char *des)
{
	char assetIdLen;
	int index;
#ifdef AMS_PLAYBACK_EXTENDED_EVENT
	unsigned char len;
#endif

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
#ifdef AMS_PLAYBACK_EXTENDED_EVENT
			len = des[26];		//get server id length
			newPlay_.SetServerId(des + 27, len);
			SetRecordType(EV_PLAYBACK_EX);
#else
			SetRecordType(EV_PLAYBACK);
#endif
			SetEventClass(newPlay_.GetDataClass());
			break;
		case PLAY_OFF:
			currPlay_.SetChannelObjectId(0);
			SetEventClass(0);
			SetRecordType(NO_CHANGE);
			break;
		case PLAY_TIMERTICK:
// 			SetEventClass(newPlay_.GetDataClass());
// 			SetRecordType(EV_PLAYBACK);
			break;
		case PLAY_START_PDL:
			assetIdLen = des[1];
			newPlay_.SetAssetId(des + 2, assetIdLen);
			index = (2 + assetIdLen);
			newPlay_.SetOffset(SetLong(des + index));
			index += 4;
			newPlay_.SetSpeed(SetLong(des + index));
			index += 4;
#ifdef AMS_PLAYBACK_EXTENDED_EVENT
			index += 4;         //skip IP catalog Id (4 bytes)
			len = des[index];   //get group Id Length
			index += 1;         //skip group id length field
			index += len;       //skip group id field
			len = des[index];   //get content id length
			index += 1;         //skip content id length field
			index += len;       //skip content id field
			len = des[index];   //get server id length
			newPlay_.SetServerId(des + index + 1, len);
			SetRecordType(EV_PLAYBACK_PDL_EX);
#else
			SetRecordType(EV_PLAYBACK_PDL);
#endif
			SetEventClass(4096); //the 13th bit
			break;
		case SPEED_PDL:
			assetIdLen = des[1];
			newPlay_.SetAssetId(des + 2, assetIdLen);
			index = (2 + assetIdLen);
			newPlay_.SetOffset(SetLong(des + index));
			index += 4;
			newPlay_.SetSpeed(SetLong(des + index));
			index += 4;
#ifdef AMS_PLAYBACK_EXTENDED_EVENT
			len = des[index];   //get server id length
			newPlay_.SetServerId(des + index + 1, len);
			SetRecordType(EV_PLAYBACK_PDL_EX);
#else
			SetRecordType(EV_PLAYBACK_PDL);
#endif
			SetEventClass(4096); //the 13th bit
			break;
		case OFFSET_PDL:
			assetIdLen = des[1];
			newPlay_.SetAssetId(des + 2, assetIdLen);
			index = (2 + assetIdLen);
			newPlay_.SetOffset(SetLong(des + index));
			index += 4;
			newPlay_.SetSpeed(SetLong(des + index));
			index += 4;
#ifdef AMS_PLAYBACK_EXTENDED_EVENT
			index += 8;         //skip start offset (4 bytes) and end offset (4 bytes)
			index += 4;         //skip duration field
			len = des[index];   //get server id length
			newPlay_.SetServerId(des + index + 1, len);
			SetRecordType(EV_PLAYBACK_PDL_EX);
#else

			SetRecordType(EV_PLAYBACK_PDL);
#endif
			SetEventClass(4096); //the 13th bit
			break;
		case PLAY_OFF_PDL:
			assetIdLen = des[1];
			newPlay_.SetAssetId(des + 2, assetIdLen);
			des+= (2 + assetIdLen);
			newPlay_.SetStartOffset(SetLong(des));
			newPlay_.SetEndOffset(SetLong(des + 4));
			newPlay_.SetDuration(SetLong(des + 8));
			SetEventClass(4096); //the 13th bit
			SetRecordType(EV_STOP_PLAYBACK_PDL);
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
			SetRecordType(NO_CHANGE);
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


