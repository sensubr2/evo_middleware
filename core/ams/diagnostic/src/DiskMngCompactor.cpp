extern "C"{
#include "xtv1_037.h"
}
#include <diagnostic/inc/DiskMngCompactor.h>
#include "amsDebug.h"

extern "C" {
	int AMS_IsPvrModeEnabled();
}

AMS_DEBUG_DEFINE_FILE_INFO("DickMngCompactor.cpp");
/******************************************************
*
******************************************************/
void DiskMngCompactor::WriteData(OutBufferBe &b)
{
	AMS_DEBUG_DEFINE_FUNC_INFO("DiskMngCompactor::WriteData");

	XULONG freeSize = 0;

	XQUOTA_GetFreeSizeInKB( networkPartitionID_, &freeSize );
	b << (unsigned char)AMS_NETWORK_PARTITION_ID << freeSize;
	AMS_DEBUG_TRACE(("network quota = %d\n",freeSize));

	//Write again the EV_DISK_MNG and time offset (Old ICD)
    unsigned short tso = WriteTimeStamp(b);
	b << (unsigned char)recType_ << tso;  
	
	freeSize = 0;
	XQUOTA_GetFreeSizeInKB(XQUOTA_ID_USER, &freeSize);
	b << (unsigned char)AMS_USER_PARTITION_ID << freeSize;
	AMS_DEBUG_TRACE(("user quota = %d\n",freeSize));

#ifdef AMS_FEATURE_XADS
	b << (unsigned char)recType_ << tso;  
	freeSize = 0;
	XQUOTA_GetFreeSizeInKB(XQUOTA_ID_XAD, &freeSize);
	b << (unsigned char)AMS_XADS_PARTITION_ID << freeSize;
	AMS_DEBUG_TRACE(("Ad quota = %d\n",freeSize));
#endif

}

/******************************************************
*
******************************************************/
void DiskMngCompactor::Store(const char *des)
{
	AMS_DEBUG_DEFINE_FUNC_INFO("DiskMngCompactor::Store");

	evClass_ = 0;
	recType_ = NO_CHANGE;

	if(AMS_IsPvrModeEnabled() == 0)
	{
		return;
	}

	switch((des[0] & 0xff)){
		case PREPARE_FORWARD:
		case CALLBACK_TIMER:
			evClass_ = diskData_.GetDataClass();
			recType_ = EV_DISK_MNG;
			break;
		default:
			break;
	}
}
