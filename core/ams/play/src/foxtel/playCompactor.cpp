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
		AMS_DEBUG_TRACE((" FOXTEL PlayCompactor: Write EV_PLAYBACK\n"));
		b  << newPlay_.GetChannelKey()
		   << newPlay_.GetRecordedTime()
		   << newPlay_.GetSpeed()
		   << newPlay_.GetReviewBufferFlag()
		   << newPlay_.GetBookingType();
		copyData();
        break;
	case EV_END_PLAYBACK_FILE:
		AMS_DEBUG_TRACE((" FOXTEL PlayCompactor: Write EV_END_PLAYBACK_FILE\n"));
		 b << newPlay_.GetChannelKey()
		   << newPlay_.GetRecordedTime()
		   << newPlay_.GetReviewBufferFlag()
		   << newPlay_.GetBookingType();
		 copyData();
		 break;
	case EV_PLAYBACK_PDL:
		AMS_DEBUG_TRACE((" Astro PlayCompactor: Write EV_PLAYBACK_PDL\n"));
		b	<< newPlay_.GetProgId()
			<< newPlay_.GetCatalogId()
			<< newPlay_.GetOffset()
			<< newPlay_.GetSpeed();
		copyData();
		break;
	case EV_END_PLAYBACK_PDL:
		AMS_DEBUG_TRACE((" Astro PlayCompactor: Write EV_END_PLAYBACK_PDL\n"));
		b	<< newPlay_.GetProgId()
			<< newPlay_.GetCatalogId();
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
    long RecordedTime = 0;
	char assetIdLen;

	//SetEventClass(0);
	//SetRecordType(NO_CHANGE);

   
    switch((des[0] & 0xff)){
        case PLAY_START:
        case SPEED:
        case OFFSET:
            RecordedTime = SetLong(des + 5);
	if (RecordedTime == 0){
		AMS_DEBUG_TRACE(("AMS: PlayCompactor ignore from this message - recorded time = 0\n"));
		return;
	}
			newPlay_.SetChannelKey(SetShort(des + 3));
			newPlay_.SetRecordedTime(SetLong(des + 5));
			newPlay_.SetSpeed(SetLong(des + 9));
			newPlay_.SetReviewBufferFlag(des[13]);
			newPlay_.SetBookingType(SetLong(des + 22));
			SetEventClass(newPlay_.GetDataClass());
			SetRecordType(compare());
			break;
		case PLAY_EOF:
            RecordedTime = SetLong(des + 5);
            if (RecordedTime == 0){
                AMS_DEBUG_TRACE(("AMS: PlayCompactor ignore from this message - recorded time = 0\n"));
                return;
            }
			newPlay_.SetChannelKey(SetShort(des + 3));
			newPlay_.SetRecordedTime(SetLong(des + 5));
			newPlay_.SetReviewBufferFlag(des[9]);
            newPlay_.SetBookingType(SetLong(des + 18));
			SetEventClass(newPlay_.GetDataClass());
			SetRecordType(EV_END_PLAYBACK_FILE);
			break;
		case PLAY_OFF:
			currPlay_.SetChannelKey(0);
			SetEventClass(0);
			SetRecordType(NO_CHANGE);
			break;
		case PLAY_TIMERTICK:
/*			SetEventClass(newPlay_.GetDataClass());
			SetRecordType(compare()); */
			break;
		case PLAY_START_PDL:
		case SPEED_PDL:
		case OFFSET_PDL:
			assetIdLen = des[1];
			newPlay_.SetAssetId(des + 2, assetIdLen);
			des+= (2 + assetIdLen);
			newPlay_.SetOffset(SetLong(des));
			newPlay_.SetSpeed(SetLong(des + 4));
			newPlay_.SetProgId(SetLong(des + 8));
			newPlay_.SetCatalogId(SetLong(des + 12));
			SetEventClass(4096); //the 13th bit
			SetRecordType(EV_PLAYBACK_PDL);
			break;			
		case PLAY_EOF_PDL:
			assetIdLen = des[1];
			newPlay_.SetAssetId(des + 2, assetIdLen);
			des+= (2 + assetIdLen);
			newPlay_.SetOffset(SetLong(des));
			newPlay_.SetProgId(SetLong(des + 4));
			newPlay_.SetCatalogId(SetLong(des + 8));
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
	if((newPlay_.GetChannelKey() != currPlay_.GetChannelKey())           ||
       (newPlay_.GetRecordedTime() != currPlay_.GetRecordedTime())       ||
	   (newPlay_.GetSpeed() != currPlay_.GetSpeed())                     ||
	   (newPlay_.GetReviewBufferFlag() != currPlay_.GetReviewBufferFlag()))
    {
	   return EV_PLAYBACK;
    }

	return NO_CHANGE;
}

