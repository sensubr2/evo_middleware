#include <ssfmngr/inc/PersistData.h>
#include <ssfmngr/inc/ssfAdapter.h>
#include <framework/inc/utils.h>
#include "configParams.h"
extern "C"{
#include "ssfapi.h"
#include "ssftypes.h"

}

long PersistData::persistFileName_ = 1;
/****************************************************
*
****************************************************/
PersistData::PersistData():persistentHandle_(0)
{
	adapter_ = SsfAdapter::GetInstance();
}

/****************************************************
*
****************************************************/
void PersistData::SaveFileName(long name)
{
	char  data[4] = {0,0,0,0};

	if(persistentHandle_ == 0){
	  if((openPersistency()) != SSFAPI_OK)
		return ;
	}

	PutChar(name, (unsigned char*)(data) );
	adapter_->Seek(persistentHandle_, 0, SSF_SEEK_SET);

	adapter_->Write(persistentHandle_, data, sizeof(data));
	adapter_->Close(persistentHandle_, SSF_CLOSE);

	persistentHandle_ = 0;
}

/****************************************************
*
****************************************************/
long PersistData::ReadFileName()
{
	char data[4] = {0,0,0,0};
	int  dataLength = 4;

	if(persistentHandle_ == 0){
		if((openPersistency()) != SSFAPI_OK)
			return 0;
	}

	adapter_->Seek(persistentHandle_, 0, SSF_SEEK_SET);
	if((adapter_->Read(persistentHandle_, data, &dataLength))!= SSFAPI_OK){
		persistentHandle_ = 0;
		return 0;
	}

	persistFileName_  = SetLong(data);

	return persistFileName_;

}

/****************************************************
*
****************************************************/
int PersistData::openPersistency()
{
	if (persistentHandle_) return persistentHandle_;


	if((adapter_->Open(PERSISTENT_FILE_NAME_ , SSF_OPEN_EXISTING, &persistentHandle_)) == SSFAPI_OK)
	{
		adapter_->SetForwardMode(persistentHandle_, SSF_DO_NOT_FORWARD, SSF_FLAGS_UNCHANGED);
		return SSFAPI_OK;
	}

	if((adapter_->Open(PERSISTENT_FILE_NAME_ , SSF_CREATE_ALWAYS,&persistentHandle_)) == SSFAPI_OK)
	{
		adapter_->SetForwardMode(persistentHandle_, SSF_DO_NOT_FORWARD, SSF_FLAGS_UNCHANGED);
		persistFileName_ = 0;
		return SSFAPI_OK;
	}

	persistentHandle_ = 0;
	return SSFAPI_ERROR;
}
