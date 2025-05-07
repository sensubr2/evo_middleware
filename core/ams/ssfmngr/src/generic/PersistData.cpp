#include "PersistData.h"
#include "ssfAdapter.h"
#include "utils.h"
#include "configParams.h"
#include "outBuffer.h"

extern "C"{
#include "ssfapi.h"
#include "ssftypes.h"
}
#include "amsDebug.h"


AMS_DEBUG_DEFINE_FILE_INFO("PersistDataNV.cpp");
long PersistData::persistFileName_ = 1;
/****************************************************
*
****************************************************/
PersistData::PersistData():persistentHandle_(0)
{
	AMS_DEBUG_DEFINE_FUNC_INFO("PersistData::PersistData");

	adapter_ = SsfAdapter::GetInstance();
}

/****************************************************
*
****************************************************/
void PersistData::SaveFileName(long name)
{
	AMS_DEBUG_DEFINE_FUNC_INFO("PersistData::SaveFileName");

	persistFileName_ = name;

	saveToFile();
}

/****************************************************
*
****************************************************/
void PersistData::SaveForwardTime(long time)
{
	AMS_DEBUG_DEFINE_FUNC_INFO("PersistData::SaveForwardTime");

	persistLastForwardTime_ = time;

	AMS_DEBUG_TRACE(("save last forward time =  :%d\n", persistLastForwardTime_));

	saveToFile();
}

/****************************************************
*
****************************************************/
long PersistData::ReadFileName()
{
	AMS_DEBUG_DEFINE_FUNC_INFO("PersistData::ReadFileName");

	readFile();

	return persistFileName_;
}

/****************************************************
*
****************************************************/
long PersistData::ReadLastForwardTime()
{
	AMS_DEBUG_DEFINE_FUNC_INFO("PersistData::ReadLastForwardTime");

	readFile();

	AMS_DEBUG_TRACE(("read last forward time =  :%d\n", persistLastForwardTime_));
	return persistLastForwardTime_;
}

/****************************************************
*
****************************************************/
int PersistData::openPersistency()
{
	AMS_DEBUG_DEFINE_FUNC_INFO("PersistData::openPersistency");

	if (persistentHandle_) return persistentHandle_;

	if((adapter_->Open(PERSISTENT_FILE_NAME_ , SSF_OPEN_EXISTING, &persistentHandle_)) == SSFAPI_OK)
	{
		adapter_->SetForwardMode(persistentHandle_, SSF_DO_NOT_FORWARD, SSF_FLAGS_UNCHANGED);
        return SSFAPI_OK;
	}

	if((adapter_->Open(PERSISTENT_FILE_NAME_ , SSF_CREATE_ALWAYS,&persistentHandle_)) == SSFAPI_OK)
	{
		adapter_->SetForwardMode(persistentHandle_, SSF_DO_NOT_FORWARD, SSF_FLAGS_UNCHANGED);
		persistFileName_ = 1;
		persistLastForwardTime_ = 0;
		SaveFileName(1);
		SaveForwardTime(0);
		return SSFAPI_OK;
	}

	persistentHandle_ = 0;
	return SSFAPI_ERROR;
}

/****************************************************
*
****************************************************/
void PersistData::readFile()
{
	AMS_DEBUG_DEFINE_FUNC_INFO("PersistData::readFile");

	char data[8] = {0,0,0,0,0,0,0,0};
	int  dataLength = 0;


	if(persistentHandle_ == 0){
		if((openPersistency()) != SSFAPI_OK)
			return;
	}

	dataLength = adapter_->FileSize(persistentHandle_);
	
	adapter_->Seek(persistentHandle_, 0, SSF_SEEK_SET);
	if((adapter_->Read(persistentHandle_, data, &dataLength))!= SSFAPI_OK){
		adapter_->Close(persistentHandle_, SSF_CLOSE);
		persistentHandle_ = 0;
		return;
	}

	persistFileName_        = SetLong(data);

	if( dataLength < 8)
	{
		persistLastForwardTime_ = 0;
	}
	else
	{
		persistLastForwardTime_ = SetLong(data + 4);
	}
	
	return ;
}

/****************************************************
*
****************************************************/
void PersistData::saveToFile()
{
	AMS_DEBUG_DEFINE_FUNC_INFO("PersistData::SaveFileName");

	unsigned char  data[8] = {0,0,0,0,0,0,0,0};
	OutBufferBe		b(data);
	int  dataLength = 8;


	if(persistentHandle_ == 0){
		if((openPersistency()) != SSFAPI_OK)
			return ;
	}
    b << (unsigned long)persistFileName_ << (unsigned long)persistLastForwardTime_;
	
	adapter_->Seek(persistentHandle_, 0, SSF_SEEK_SET);

	adapter_->Write(persistentHandle_, (char*) data, dataLength);
	adapter_->Close(persistentHandle_, SSF_CLOSE);

	persistentHandle_ = 0;
}
