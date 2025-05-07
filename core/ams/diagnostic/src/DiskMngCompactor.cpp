extern "C"{
#include "xtv1_037.h"
}
#include <diagnostic/inc/DiskMngCompactor.h>
#include "amsDebug.h"
#include "config.h"

extern "C" {
	int AMS_IsPvrModeEnabled();
}

bool sendHDDData = true; 

AMS_DEBUG_DEFINE_FILE_INFO("DiskMngCompactor.cpp");
/******************************************************
*
******************************************************/
void DiskMngCompactor::WriteData(OutBufferBe &b)
{
	AMS_DEBUG_DEFINE_FUNC_INFO("DiskMngCompactor::WriteData");

	XULONG freeSize = 0;

	b << (unsigned char)AMS_NETWORK_PARTITION_ID << networkQuotaFreeSize_;
	AMS_DEBUG_TRACE(("network quota = %d\n",networkQuotaFreeSize_));

	//Write again the EV_DISK_MNG and time offset (Old ICD)
    unsigned short tso = WriteTimeStamp(b);
	b << (unsigned char)recType_ << tso;

	b << (unsigned char)AMS_USER_PARTITION_ID << userQuotaFreeSize_;
	AMS_DEBUG_TRACE(("user quota = %d\n",userQuotaFreeSize_));
	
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
        case IMMEDIATE_CALLBACK:
	case RANDOMIZE_TIMER_CALLBACK:

			XQUOTA_GetFreeSizeInKB(XQUOTA_ID_NETWORK, &networkQuotaFreeSize_);
			XQUOTA_GetFreeSizeInKB(XQUOTA_ID_USER, &userQuotaFreeSize_);
			
			if(false == isHDDDataReadyToSend())
			{
				break;
			}

			evClass_ = diskData_.GetDataClass();
			recType_ = EV_DISK_MNG;
			break;
			
		default:
			break;
	}
}

bool DiskMngCompactor::isHDDDataReadyToSend()
{
    AMS_DEBUG_DEFINE_FUNC_INFO("DiskMngCompactor::isHDDDataReadyToSend");

    if (true == DISK_REPORT_TIME_INTERVAL)
    {
        /* Send the HDD data for the first time after bootup */
        if (true == sendHDDData)
        {
            AMS_DEBUG_TRACE(("Sending HDD data for the first time after bootup !!"));
            sendHDDData = false;
            forwardRecurrenceCheck_ = forwardRecurrenceCheck_ + (Config::GetInstance()->GetForwardRecurrence());
            return true;
        }
        
        /* Report diagnostic HDD data every HDD_DIAG_REPORT_WINDOW_TIME or more occurence */
        if ((Config::GetInstance()->GetForwardRecurrence()) < HDD_DIAG_REPORT_WINDOW_TIME &&
            forwardRecurrenceCheck_ < HDD_DIAG_REPORT_WINDOW_TIME)
        {
            AMS_DEBUG_TRACE(("Waiting for %dHr or more - [%d Hr] elapsed !!", HDD_DIAG_REPORT_WINDOW_TIME/SEC_PER_HR, forwardRecurrenceCheck_/SEC_PER_HR));
            forwardRecurrenceCheck_ = forwardRecurrenceCheck_ + (Config::GetInstance()->GetForwardRecurrence());
            return false;
        }
        else /* Wait for HDD_DIAG_REPORT_WINDOW_TIME is over */
        {
            AMS_DEBUG_TRACE(("Wait for %dHr or more is over !!", HDD_DIAG_REPORT_WINDOW_TIME/SEC_PER_HR));
            forwardRecurrenceCheck_ = 0;
            
            /* Write into AMS log file, only if any of the quota space is exceeding 1GB usage over every HDD_DIAG_REPORT_WINDOW_TIME */
            if ((((Config::GetInstance()->GetNetworkQuotaFreeSpace()) - networkQuotaFreeSize_) >= GIGABYTES_IN_KB) ||
                (((Config::GetInstance()->GetUserQuotaFreeSpace()) - userQuotaFreeSize_) >= GIGABYTES_IN_KB))
            {       
                /* Resetting the network and user quota space value after exceeding usage disk data is logged */
                Config::GetInstance()->SetNetworkQuotaFreeSpace(networkQuotaFreeSize_);
                Config::GetInstance()->SetUserQuotaFreeSpace(userQuotaFreeSize_);
                AMS_DEBUG_TRACE(("Sending the HDD data as the previous logged data usage exceeds 1GB !!"));
                return true;
            }
            AMS_DEBUG_TRACE(("Not sending the HDD data as the previous logged data usage DOES NOT exceeds 1GB !!"));
            return false;
        }
    }
    return true;
}
