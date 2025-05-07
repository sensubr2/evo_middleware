#include "ams.h"
#include "DiskMngCompactor.h"
#include "amsDebug.h"

AMS_DEBUG_DEFINE_FILE_INFO("DickMngCompactor.cpp");
/******************************************************
*
******************************************************/
void DiskMngCompactor::WriteData(OutBufferBe &b)
{
	AMS_DEBUG_DEFINE_FUNC_INFO("DiskMngCompactor::WriteData");

	XULONG	freeSize = 0;
	XI64h	freeSize64 = 0;

	if( TIVO_NDS_STATUS_OK == NDS_OS_GetReservedPartitionFreeSpaceKb( &freeSize64 ) )
	{
		freeSize = long( freeSize64 );
		b << (unsigned char)AMS_NETWORK_PARTITION_ID << freeSize;
		AMS_DEBUG_TRACE(("network quota = %d\n",freeSize));
	}
	else
	{
		AMS_DEBUG_WARN(("Error get network quota\n"));
	}

	//Write again the EV_DISK_MNG and timeoffset (Old ICD)
    unsigned short tso = WriteTimeStamp(b);
	b << (unsigned char)recType_ << tso;  
	
	freeSize = 0;
	freeSize64 = 0;
	if( TIVO_NDS_STATUS_OK == NDS_OS_GetUserPartitionFreeSpaceKb( &freeSize64 ) )
	{
		freeSize = long( freeSize64 );
		b << (unsigned char)AMS_USER_PARTITION_ID << freeSize;
		AMS_DEBUG_TRACE(("user quota = %d\n",freeSize));
	}
	else
	{
		AMS_DEBUG_WARN(("Error get user quota\n"));
	}
}

/******************************************************
*
******************************************************/
void DiskMngCompactor::Store(const char *des)
{
	AMS_DEBUG_DEFINE_FUNC_INFO("DiskMngCompactor::Store");

	evClass_ = 0;
	recType_ = NO_CHANGE;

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
