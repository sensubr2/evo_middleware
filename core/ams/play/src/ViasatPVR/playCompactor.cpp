#include <play/inc/playCompactor.h>
#include <framework/inc/utils.h>
#include "amsDebug.h"
#include <string.h>

AMS_DEBUG_DEFINE_FILE_INFO("playCompactor.cpp");
/************************************************
*
************************************************/
#define ZERO_GROUP_ID "groupid://0"
#define ZERO_GROUP_ID_LEN strlen(ZERO_GROUP_ID)
#define ZERO_PROG_ID "programid://0"
#define ZERO_PROG_ID_LEN strlen(ZERO_PROG_ID)

void PlayCompactor::WriteData(OutBufferBe &b)
{
	AMS_DEBUG_DEFINE_FUNC_INFO("PlayCompactor::WriteData");
    switch( recType_ )
	{
		case EV_PLAYBACK_PDL:
			b	<< newPlay_.GetCatalogId();
			b.SetIdx(newPlay_.GetGroupIdLen());
			b	<< newPlay_.GetGroupIdLen()
				<< newPlay_.GetGroupId();
			b.SetIdx(newPlay_.GetProgIdLen());
			b	<< newPlay_.GetProgIdLen()
				<< newPlay_.GetProgId()
				<< newPlay_.GetOffset()
				<< newPlay_.GetSpeed();
			copyData();
			SetRecordType(NO_CHANGE);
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
	// 	SetEventClass(0);
	// 	SetRecordType(NO_CHANGE);
	char assetIdLen;
	char groupIdLen;
	char progIdLen;

	switch((des[0] & 0xff)){
		case PLAY_START:
		case SPEED:
		case OFFSET:
			SetRecordType(NO_CHANGE);
			break;
		case SPEED_PDL:
		case OFFSET_PDL:
		case PLAY_TIMERTICK:
// 			SetEventClass(newPlay_.GetDataClass());
// 			SetRecordType(EV_PLAYBACK);
			break;
		case PLAY_START_PDL:
			assetIdLen = des[1];
			newPlay_.SetAssetId(des + 2, assetIdLen);
			des+= (2 + assetIdLen);
			newPlay_.SetOffset(SetLong(des));
			newPlay_.SetSpeed(SetLong(des + 4));
			newPlay_.SetCatalogId(SetLong(des + 8));
			groupIdLen = des[12];
			if(groupIdLen != 0){
				newPlay_.SetGroupId(des + 13, groupIdLen);
				newPlay_.SetProgId(ZERO_PROG_ID, ZERO_PROG_ID_LEN);
			}
			else{
				progIdLen = des[13];
				newPlay_.SetGroupId(ZERO_GROUP_ID, ZERO_GROUP_ID_LEN);
				newPlay_.SetProgId(des + 14, progIdLen);
			}

			SetEventClass(4096); //the 13th bit
			SetRecordType(EV_PLAYBACK_PDL);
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


