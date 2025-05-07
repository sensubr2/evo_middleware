#include "CFCompactor.h"
#include "utils.h"
#include "VerifierAdapter.h"
#include "ssfAdapter.h"
#include "amsDebug.h"
#include "config.h"
#include "Timer.h"

AMS_DEBUG_DEFINE_FILE_INFO("CFCompactor.cpp");
/****************************************************
*
****************************************************/
CFCompactor::CFCompactor(EventProcessor *e): Compactor(e),fileHandle_(0), CFCounter_(0)
{
	ssfAdapter_ = SsfAdapter::GetInstance();
	AMS_Memset(CFData_, 0, CF_DATA_SIZE);
}

/****************************************************
*
****************************************************/
void CFCompactor::Send(const char *des)
{
	AMS_DEBUG_DEFINE_FUNC_INFO("CFFCompactor::Send");

	Store(des);
}

/******************************************************
*
******************************************************/
void CFCompactor::ReadData()
{
	AMS_DEBUG_DEFINE_FUNC_INFO("CFFCompactor::ReadData");
	int rc   = SSFAPI_OK;
	int len = CF_DATA_SIZE;

	rc = ssfAdapter_->Open(CF_FILE_NAME, SSF_OPEN_EXISTING, &fileHandle_);
	if (rc ==  SSFAPI_OK)
	{
		AMS_DEBUG_TRACE(("Read CF file data"));
		ssfAdapter_->Read(fileHandle_,(char*)CFData_, &len);
		CFCounter_ = SetShort((char* )CFData_ + CF_DATA_POSITION);
		return;
	}
    AMS_DEBUG_TRACE(("CF file not found"));
	fileHandle_ = 0;
    CFCounter_ = 0;
}

/******************************************************
*
******************************************************/
void CFCompactor::WriteData(OutBufferBe &b)
{
	AMS_DEBUG_DEFINE_FUNC_INFO("CFFCompactor::WriteData");

	b << (unsigned char)HEADER  
		<< (unsigned char)LOG_FORMAT_VERSION 
		<< (unsigned char)CF_HEADER_FLAG
		<< VerifierAdapter::GetInstance()->GetCardId()
		<< (unsigned char)CF_CLIENT
		<< timeStamp_ 
		<< Config::GetInstance()->GetPanelId() 
		<< Config::GetInstance()->GetEventClass()
	<< (unsigned char)DATE_TIME             
		<< timeStamp_
		<< (unsigned char)EV_CALLBACK_FAILURE
		<< (unsigned short)0      /* time offset */
		<< CFCounter_;

}

/************************************************
*
************************************************/
void CFCompactor::Store(const char *des)
{
	AMS_DEBUG_DEFINE_FUNC_INFO("CFFCompactor::Store");
	OutBufferBe b(CFData_);

	switch((des[0] & 0xff)){
		case DATA_READY_TO_SEND:
			AMS_DEBUG_TRACE(("DATA_READY_TO_SEND event arrived"));
			if(!(IsInClass())) return;

			timeStamp_ = AmsTimer::GetCurrTime();
			ReadData();

			if (CFCounter_ == 0)
			{
				WriteData(b);
			}

			if (fileHandle_ == 0)
			{
				ssfAdapter_->Open(CF_FILE_NAME, SSF_CREATE_ALWAYS, &fileHandle_);
				ssfAdapter_->Write(fileHandle_, (char *)CFData_, CF_DATA_SIZE);
			}
			ssfAdapter_->Close(fileHandle_, SSF_CLOSE);
			fileHandle_ = 0;
			break;
		case CLOSE_CALLBACK_SESSION:
			AMS_DEBUG_TRACE(("CLOSE_CALLBACK_SESSION event arrived"));
			if(!(IsInClass())) return;
			ReadData();
			if (fileHandle_ != 0)
			{
				if(CFCounter_ >= 0xFFFF)
					CFCounter_ = 0;

				CFCounter_++;
				AMS_DEBUG_TRACE(("CF Callback counter increase = %d", CFCounter_));
				Char((short)CFCounter_,(CFData_ + CF_DATA_POSITION));
				ssfAdapter_->Seek(fileHandle_, 0, SSF_SEEK_SET);
				ssfAdapter_->Write(fileHandle_, (char *)CFData_, CF_DATA_SIZE);
				ssfAdapter_->Close(fileHandle_, SSF_CLOSE);
				fileHandle_ = 0;
			}
			break;
		case REMOVE_PANEL:
		case CHANGE_PANEL:
			ssfAdapter_->Delete(CF_FILE_NAME);
			CFCounter_ = 0;
			AMS_DEBUG_TRACE(("CHANGE_PANEL event arrived CF file delete"));
			break;
		case CHANGE_EVENT_CLASS:
			AMS_DEBUG_TRACE(("CHANGE_EVENT_CLASS event arrived"));
			if(!(IsInClass())) return;

			ReadData();
			if (fileHandle_ != 0)
			{
				WriteData(b);
				ssfAdapter_->Seek(fileHandle_, 0, SSF_SEEK_SET);
				ssfAdapter_->Write(fileHandle_, (char*)CFData_, CF_DATA_SIZE);
				ssfAdapter_->Close(fileHandle_, SSF_CLOSE);
				fileHandle_ = 0;
			}
			break;
		default:
			break;
	}
}

/************************************************
*
************************************************/
bool CFCompactor::IsInClass()
{
	AMS_DEBUG_DEFINE_FUNC_INFO("CFFCompactor::IsInClass");

	SetEventClass(data_.GetDataClass());

	if (!(evClass_ & Config::GetInstance()->GetEventClass()))
	{
		AMS_DEBUG_TRACE(("STB history class disable "));
		return false;
	}

	return true;
}



