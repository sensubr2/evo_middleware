#include "System.h"
#include "Timer.h"
#include "ssfMngr.h"
#include "ssfAdapter.h"
#include "outBuffer.h"
#include "amsQueue.h"
#include "VerifierAdapter.h"
#include "utils.h"
#include "config.h"
#include "amsDebug.h"

#ifndef SEC_PER_DAY /* digibox */
#define	SEC_PER_DAY  (60 * 60 * 24)
#endif /* SEC_PER_DAY */

#ifndef CUSTOM_AMS_RANDOMIZATION_INTERVAL
#define AMS_RANDOMIZATION_INTERVAL 0
#endif


AMS_DEBUG_DEFINE_FILE_INFO("ssfMngr.cpp");
/************************************************
*
************************************************/
SsfMngr::SsfMngr():
fileHandle_(0),
fileName_(0),
startConnWin_(0),
InitTimeStamp_(0),
Initsys_(0),
reboot_reason_(0)
{
	AMS_DEBUG_DEFINE_FUNC_INFO("SsfMngr::SsfMngr");

	adapter_ = SsfAdapter::GetInstance();
}

/****************************************************
*
****************************************************/
SsfMngr* SsfMngr::GetInstance()
{
	AMS_DEBUG_DEFINE_FUNC_INFO("SsfMngr::GetInstance");
	static SsfMngr ssfMngr;
	return &ssfMngr;
}

/************************************************
*
************************************************/
void SsfMngr::CallbackTimerArrived(const char *)
{
	AMS_DEBUG_DEFINE_FUNC_INFO("SsfMngr::CallbackTimerArrived");

	if (Config::GetInstance()->GetPanelId() == 0) 
	{
		AMS_DEBUG_TRACE(("ERR!! Config::GetInstance()->GetPanelId() = %d\n",
						Config::GetInstance()->GetPanelId()));
		return;
	}

	if (fileHandle_ == 0)
		Open();

	Close();

	if( Config::GetInstance()->IsAmsForwardParams() )
	{
		Forward();	
	}
	else
	{
		setDoForward();
	}
}

/************************************************
*
************************************************/
#ifndef VERIFIER_WITHOUT_NATIVE_NOTIFICATION_API
unsigned short SsfMngr::forwardCallback(int handle, int session_state,
										unsigned char *desc, int desc_length)
{
	AMS_DEBUG_DEFINE_FUNC_INFO("SsfMngr::forwardCallback");

	unsigned char	eventType = IMMEDIATE_CALLBACK;
	int				retries;
	int				retries_left;
	long			session_type;
	int				length;
	char*			p;
	unsigned char	buf[MAX_AMS_DESC_SIZE];
	OutBufferBe		b(buf);
	long            forward_status = 0;


	AMS_DEBUG_TRACE(("handle [0x%08X]\n", handle));
	if( handle != GetInstance()->SsfCallbackHandle_ )
	{
		AMS_DEBUG_ERROR(("handle Err!!! [0x%08X] != [0x%08X]\n", handle, GetInstance()->SsfCallbackHandle_));
		return SSFAPI_ERROR; /* error? */
	}

	switch( session_state )
	{
	case SSF_NC_OPEN_SESSION_STATE:
		
		break;
	case SSF_NC_CLOSE_SESSION_STATE:
		/* AMS_DEBUG_TRACE(("SSF_NC_CLOSE_SESSION_STATE ignore\n")); */
		eventType = CLOSE_CALLBACK_SESSION;
		AMS_DEBUG_TRACE(("eventType CLOSE_CALLBACK_SESSION [0x%08X]\n", eventType));
		b << eventType;
		AmsQueue::GetInstance()->PostPayload(buf, b.GetBufLength());
		for( int offset = 0; offset < desc_length; offset += length + 2 )
		{
			length = desc[offset + 1];
			if(desc[offset] == SSF_NC_SESSION_FORWARD_STATUS_DESC_TAG)
			{
				forward_status = SetLong((char*)(desc +(offset + 2)));
				AmsQueue::GetInstance()->SetLastForwardTime(AmsTimer::GetCurrTime());
		        AMS_DEBUG_TRACE(("SetLastForwardTime = %d\n", AmsTimer::GetCurrTime()));
				AmsQueue::GetInstance()->SetLastForwardStatus((char)forward_status);
				AMS_DEBUG_TRACE(("SetLastForwardStatus = %d\n", forward_status));
				return SSFAPI_OK;
			}
		}
		return SSFAPI_OK;
	default: 
		AMS_DEBUG_ERROR(("illegal session_state!!! [0x%08X]\n", session_state));
		return SSFAPI_ERROR;

	}	

	for( int offset = 0; offset < desc_length; offset += length + 2 )
	{
		length = desc[offset + 1];
		switch( desc[ offset ] )
		{
		case SSF_NC_SESSION_INFO_DESC_TAG:
			/* 0x05 0x08 0x00000010 0x00000008 */
			/* SSF_NC_SESSION_INFO_DESC_TAG descriptor_length retries retries_left */
			if( length < 0x08 )
			{
				AMS_DEBUG_ERROR(("SSF_NC_SESSION_INFO_DESC_TAG descriptor_length = %d\n", length));
				return SSFAPI_ERROR;
			}
			p = (char*)&desc[ offset + 2 ];
			retries = (int)SetLong( p );
			p = (char*)&desc[ offset + 6 ];
			retries_left = (int)SetLong( p );
			if( retries != retries_left )
			{
				/*ignore */
				AMS_DEBUG_TRACE(("[0x%08X:0x%08X]retries, ignore\n", retries, retries_left));
				return SSFAPI_OK;
			}
			break;
		case SSF_NC_SESSION_TYPE_DESC_TAG:
			/* 0x03 0x04 0x00000002 */
			/* SSF_NC_SESSION_TYPE_DESC_TAG desriptor_length session_type_SSF_NC_REGULAR_SESSION_TYPE */
			if( length < 0x04 )
			{
				AMS_DEBUG_ERROR(("SSF_NC_SESSION_TYPE_DESC_TAG descriptor_length = %d\n", length));
				return SSFAPI_ERROR;
			}
			p = (char*)&desc[ offset + 2 ];
			session_type = (int)SetLong( p );
			switch( session_type )
			{
			case SSF_NC_IMMEDIATE_SESSION_TYPE:
				AMS_DEBUG_TRACE(("SSF_NC_IMMEDIATE_SESSION_TYPE ignore\n"));
				return SSFAPI_OK;
			case SSF_NC_REGULAR_SESSION_TYPE:
				AMS_DEBUG_TRACE(("SSF_NC_REGULAR_SESSION_TYPE ignore\n"));
					return SSFAPI_OK;
			case SSF_NC_HEADEND_REQUESTED_SESSION_TYPE:
				AMS_DEBUG_TRACE(("SSF_NC_HEADEND_REQUESTED_SESSION_TYPE\n"));
					eventType = HEADEND_REQUESTED_SESSION;
				break;
			default: 
				break;
			}
			break;
		case SSF_NC_SESSION_WINDOW_DESC_TAG:
			/* 0x04 0x08 0x00002020 0x00002040 */
			/* SSF_NC_SESSION_WINDOW_DESC_TAG descriptor_length start_time end_time */
			break;
			/* END_of Ghost file */
		case SSF_NC_GROUP_ID_DESC_TAG:
			/* 0x01 0x04 0x00000001 */
			/* SSF_NC_GROUP_ID_DESC_TAG  desriptor_length forward_schema_group */
			break;
		case SSF_NC_DELAY_START_DESC_TAG:
			/* 0x02 0x04 0x00000100 */
			/* SSF_NC_DELAY_START_DESC_TAG  desriptor_length start_delay_time_before_SSF_starts_the_forward */
			break;
		default:
			break;
		}
	}
	AMS_DEBUG_TRACE(("eventType [0x%08X]\n", eventType));

	b << eventType;

	AmsQueue::GetInstance()->PostPayload(buf, b.GetBufLength());
	return SSFAPI_OK;
}
#endif /* VERIFIER_WITHOUT_NATIVE_NOTIFICATION_API */
/************************************************
*
************************************************/
void SsfMngr::ImmediateCallback( AmsEvent ev )
{
	AMS_DEBUG_DEFINE_FUNC_INFO("SsfMngr::ImmediateCallback");
	if (Config::GetInstance()->GetPanelId() == 0)
		return;

	Close();
	if( IMMEDIATE_CALLBACK == ev )
	{
		Forward();
	}

	else if(RANDOMIZE_TIMER_CALLBACK == ev)
	{
		RandomizeForward();
	}
	else /* HEADEND_REQUESTED_SESSION */
	{
		setDoForward();
	}
}

/************************************************
*
************************************************/
int SsfMngr::IsFileOpen()
{
	AMS_DEBUG_DEFINE_FUNC_INFO("SsfMngr::IsFileOpen");

	if (fileHandle_)
		return SSFAPI_OK;
	else
		return Open();
}

/************************************************
*
************************************************/
int SsfMngr::IsFileReadyToWrite(short recLen)
{
	AMS_DEBUG_DEFINE_FUNC_INFO("SsfMngr::IsFileReadyToWrite");
	int fileSize = 0;

	if (fileHandle_)
	{
		fileSize = adapter_->FileSize(fileHandle_);
		if (fileSize >= (Config::GetInstance()->GetMaxFileSize() - recLen))
		{
			AMS_DEBUG_TRACE(("There is no space to write record - open new file, fileSize=%d, recLen=%d\n", fileSize,recLen));
			Close();
		}
		else
		{
			AMS_DEBUG_TRACE(("File ready to write, fileSize=%d, recLen=%d\n", fileSize,recLen));
		}
	}

   return IsFileOpen();
}

/************************************************
*
************************************************/
void SsfMngr::InitFiles()
{
	AMS_DEBUG_DEFINE_FUNC_INFO("SsfMngr::InitFiles");

	long deleteFile = 1;
	int rc = SSFAPI_OK;
	
	AMS_DEBUG_TRACE(("start\n"));
	if (fileHandle_ != 0)
	{
	    Close(false, SSF_CLOSE_AND_DELETE, false);
		SendDeleteFile(SAMPLE_CHANGE);
	}

	for (int i = 0 ; i < (Config::GetInstance()->GetMaxFilesNum()) ; i ++)
	{
		rc = adapter_->Delete(deleteFile);
		if (rc == SSFAPI_OK)
		{
			SendDeleteFile(SAMPLE_CHANGE);
		}
		
		deleteFile ++;
	}

	if (Config::GetInstance()->GetPanelId() == 0){
		startConnWin_ = 0;
		persistency_.SaveFileName(1);
		return;
	}

	Open();
}

/*************************************************
*
*************************************************/
void SsfMngr::Init()
{
	AMS_DEBUG_DEFINE_FUNC_INFO("SsfMngr::Init");
    int rc;
	AMS_DEBUG_TRACE(("SSF_1 start\n"));
	/* Register callback */
#ifndef VERIFIER_WITHOUT_NATIVE_NOTIFICATION_API
	rc = adapter_->RegisterForwardCallback( (void*)SsfMngr::forwardCallback,
										&SsfCallbackHandle_ );
	AMS_DEBUG_TRACE(("AMS register to the SSF rc = %d\n", rc));
#endif /* VERIFIER_WITHOUT_NATIVE_NOTIFICATION_API */
	Open();
}

/*************************************************
*
*************************************************/
int SsfMngr::prepareOpenFile()
{
	AMS_DEBUG_DEFINE_FUNC_INFO("SsfMngr::prepareOpenFile");

	fileHandle_ = 0;

	if (InitTimeStamp_< 1170000000)
		SetInitTimeStamp(AmsTimer::GetCurrTime());

	if (Config::GetInstance()->GetPanelId() == 0 || getCardId() == 0)
	{
		AMS_DEBUG_TRACE(("ERR!! Config::GetInstance()->GetPanelId() = %d getCardId():%d\n",
						Config::GetInstance()->GetPanelId(), getCardId()));
		return 0;
	}

	AMS_DEBUG_TRACE(("OK!! Config::GetInstance()->GetPanelId() = %d getCardId():%d\n",
					Config::GetInstance()->GetPanelId(), getCardId()));

	fileName_ = persistency_.ReadFileName();

	AMS_DEBUG_TRACE(("persistency_file new file name = %d\n",fileName_));
	return 1;
}

/*************************************************
*
*************************************************/
int SsfMngr::Open()
{
	AMS_DEBUG_DEFINE_FUNC_INFO("SsfMngr::Open");

	AmsNotification openType = OPEN_FILE;

	AMS_DEBUG_TRACE(("enter\n"));

	if(!prepareOpenFile())
	{
		AMS_DEBUG_TRACE(("prepareOpenFile returned error\n"));
		return SSFAPI_ERROR;
	}

	if(Initsys_ == 0){
		if (openExisting() == SSFAPI_OK){
			openType = OPEN_EXISTING_FILE;
		}
		Initsys_ = 1;
	}

	if (openType != OPEN_EXISTING_FILE){
		if(openNew() != SSFAPI_OK)  return SSFAPI_ERROR;
	}

	if (Config::GetInstance()->OnceCalbackPerPeriod()){
		adapter_->SetForwardMode(fileHandle_,SSF_DO_NOT_FORWARD, SSF_FLAGS_UNCHANGED);
		AMS_DEBUG_TRACE(("Set SSF_DO_NOT_FORWARD state on file %d\n", fileName_));
	}

	SendToObservers(openType);

	if (adapter_->FileSize(fileHandle_) < HEADER_SIZE){
		AMS_DEBUG_TRACE(("Close and Delete file , file size < HEADER SIZE\n"));
		adapter_->Close(fileHandle_, SSF_CLOSE_AND_DELETE);
		fileHandle_ = 0;
		return SSFAPI_ERROR;
	}

	adapter_->Flush(fileHandle_);

	return SSFAPI_OK;   
}

/************************************************
*  
************************************************/
int SsfMngr::openExisting()
{
	AMS_DEBUG_DEFINE_FUNC_INFO("SsfMngr::openExisting");

	int rc   = SSFAPI_OK;

	rc = adapter_->Open(fileName_, SSF_OPEN_EXISTING, &fileHandle_);

	if ((rc != SSFAPI_OK ) || (adapter_->FileSize(fileHandle_) < HEADER_SIZE)){
		adapter_->Close(fileHandle_,SSF_CLOSE);
		fileHandle_ = 0;
		return SSFAPI_ERROR;
	}

	if(Config::GetInstance()->GetFillFileToMaxSize() == 0){
		Close(false,SSF_CLOSE,false);
		return SSFAPI_ERROR;
	}

	rc = adapter_->Seek(fileHandle_,0,SSF_SEEK_END);

	return rc;
}

/************************************************
*  
************************************************/
int SsfMngr::openNew()
{
	AMS_DEBUG_DEFINE_FUNC_INFO("SsfMngr::openNew");

	int rc = SSFAPI_OK;

	fileName_ = persistency_.ReadFileName();
	rc = adapter_->Open(fileName_, SSF_OPEN_EXISTING, &fileHandle_);
	if (rc == SSFAPI_OK)
	{
		Close(false,SSF_CLOSE, false);
		SendDeleteFile(MAX_FILES_REACHED);
	}

	rc = adapter_->Open(fileName_, SSF_CREATE_ALWAYS, &fileHandle_);

	if (rc != SSFAPI_OK){
		if (rc == SSFAPI_OUT_OF_RESOURCES){
			freeMemory();
		}
		fileHandle_ = 0;
		return SSFAPI_ERROR;
	}

	return SSFAPI_OK;
}

/************************************************
*
************************************************/
void SsfMngr::Write(short recordLen, char *recBuff, bool checkState)
{
	AMS_DEBUG_DEFINE_FUNC_INFO("SsfMngr::Write");

	int i = 1;
	int rc = 0;

	if ((Config::GetInstance()->GetPanelId() == 0) || (recordLen == 0)) return;

	if (fileHandle_ == 0){
		AMS_DEBUG_ERROR(("UNSUSPECTED ERROR there is no file_handle for write\n"));
		return; 
	}

	rc = adapter_->Write( fileHandle_ , recBuff, recordLen);

	//If Write fails, try to delete and then write again
	while ((rc != SSFAPI_OK) && (rc != SSFAPI_MEDIA_BUSY) && (i++ < (Config::GetInstance()->GetMaxFilesNum()))) {
		freeMemory();
		rc = adapter_->Write( fileHandle_ , recBuff, recordLen);
	}

	if (rc != SSFAPI_OK){
		AMS_DEBUG_ERROR(("failed rc = %d\n", rc));
		return;
	}

#ifdef AMS_DEBUG 
	AMS_DEBUG_TRACE(("Record. FileName = %d, Len = %d",fileName_, recordLen));
	AMS_DEBUG_RESET_BUF;
	AMS_DEBUG_ADD_2_BUF(("Data = "));
	for( i = 0; i < recordLen ; i++ )
	{
		AMS_DEBUG_ADD_2_BUF(("%02x", recBuff[i] & 0xFF));
		if( i < ( recordLen - 1 ) )
			AMS_DEBUG_ADD_2_BUF(("-"));
	}
	AMS_DEBUG_OUT_TRACE;
#endif

	if(checkState  ==  true)
		checkFileState();
}

/*************************************************
*
*************************************************/
void SsfMngr::Close(bool open_new, unsigned short mode, bool write_eof)
{
	AMS_DEBUG_DEFINE_FUNC_INFO("SsfMngr::Close");

	if (fileHandle_ == 0) return;

	if((!(Config::GetInstance()->SendEmptyFile())) && (adapter_->FileSize(fileHandle_) <= (HEADER_SIZE+DATE_TIME_REC_SIZE))){
		mode = SSF_CLOSE_AND_DELETE;
		AMS_DEBUG_TRACE(("Empty file close and delete\n" ));
	}

	persistency_.SaveFileName(GetNewFileName(fileName_)); 

	if (write_eof)
		SendToObservers(CLOSE_FILE);
	
#ifdef AMS_DEBUG 
	printFile(fileHandle_);
#endif

	if (!(Config::GetInstance()->OnceCalbackPerPeriod()))
	{
		SendToObservers(DATA_READY_TO_SEND);
	}


	adapter_->Close(fileHandle_, mode);
	fileHandle_ = 0;

	if (open_new) Open();
}

/*************************************************
*
*************************************************/
void SsfMngr::Forward()
{
	AMS_DEBUG_DEFINE_FUNC_INFO("SsfMngr::Forward");

	int i = 1;
	long name;

	setDoForward();
	name = GetPreviousFileName(fileName_);
	while ((adapter_->RequestImmediateForward(name, 0)!= SSFAPI_OK) && (i++ < (Config::GetInstance()->GetMaxFilesNum()))){
		name = GetPreviousFileName(name);
	}
}

/*************************************************
*
*************************************************/
void SsfMngr::RandomizeForward()
{
	AMS_DEBUG_DEFINE_FUNC_INFO("SsfMngr::RandomizeForward");

	int i = 1;
	long name;

	setDoForward();
	name = GetPreviousFileName(fileName_);
	while ((adapter_->RequestImmediateForward(name, AMS_RANDOMIZATION_INTERVAL)!= SSFAPI_OK) && (i++ < (Config::GetInstance()->GetMaxFilesNum()))){
		name = GetPreviousFileName(name);
	}
}

/*************************************************
*
*************************************************/
void SsfMngr::setDoForward()
{
	AMS_DEBUG_DEFINE_FUNC_INFO("SsfMngr::setDoForward");

	int handle;
	unsigned short mode = SSF_CLOSE;
	long num = 0;

	if (!(Config::GetInstance()->OnceCalbackPerPeriod()))
		return;
	AMS_DEBUG_TRACE(("start\n")); 
	for (long i = 1; i <= (Config::GetInstance()->GetMaxFilesNum()) ; i ++){
		handle = 0;
		mode = SSF_CLOSE;
		if(adapter_->Open(i , SSF_OPEN_EXISTING, &handle) == SSFAPI_OK)
		{
			adapter_->SetForwardMode(handle, SSF_DO_FORWARD, SSF_FLAGS_UNCHANGED);
			if((!(Config::GetInstance()->SendEmptyFile())) && (adapter_->FileSize(handle) <= HEADER_SIZE))
			{
				mode = SSF_CLOSE_AND_DELETE;
			}
			else
			{
				num++;
			}
			adapter_->Close(handle, mode);
			AMS_DEBUG_TRACE(("File %d set to forward mode\n", i));
		}
	}

	if (num > 0)
		SendToObservers(DATA_READY_TO_SEND);
	

	AMS_DEBUG_TRACE(("%d files ready to forward!\n", num));
}

/*************************************************
*
*************************************************/
void SsfMngr::checkFileState()
{
	AMS_DEBUG_DEFINE_FUNC_INFO("SsfMngr::checkFileState");

	if (adapter_->FreeSpace(fileHandle_) < Config::GetInstance()->GetThresholdSize()) 
		Forward();
}

/*************************************************
*
*************************************************/
void SsfMngr::freeMemory()
{
	AMS_DEBUG_DEFINE_FUNC_INFO("SsfMngr::freeMemory");

	long deleteFile = GetOldestFile(fileName_);
	int rc = 0, i = 1;
	
	AMS_DEBUG_TRACE(("start\n"));
	rc = adapter_->Delete(deleteFile);

	//While delete fails, try to delete the oldest file (until max file name)
	while((rc != SSFAPI_OK) && (i++ < (Config::GetInstance()->GetMaxFilesNum()))){
		deleteFile = GetOldestFile(deleteFile);
		rc = adapter_->Delete(deleteFile);
	}
    
	if (rc == SSFAPI_OK)
	{
		SendDeleteFile(MEMORY_FULL);
	}
}

/*************************************************
*
*************************************************/
long SsfMngr::GetPreviousFileName(long name)
{
	AMS_DEBUG_DEFINE_FUNC_INFO("SsfMngr::GetPreviousFileName");

	if (name < 2) 
		return (Config::GetInstance()->GetMaxFilesNum());

	return (name - 1);
}

/*************************************************
*
*************************************************/
long SsfMngr::GetOldestFile(long name)
{
	AMS_DEBUG_DEFINE_FUNC_INFO("SsfMngr::GetOldestFile");

	return GetNewFileName(name);
}

/*************************************************
*
*************************************************/
long SsfMngr::GetNewFileName(long name)
{
	AMS_DEBUG_DEFINE_FUNC_INFO("SsfMngr::GetNewFileName");

	if(name < (Config::GetInstance()->GetMaxFilesNum())) 
		name++;
	else
		name = 1;

	return name;
}

/*************************************************
*
*************************************************/
void SsfMngr::SendDeleteFile(DeleteFileReason reason)
{
	AMS_DEBUG_DEFINE_FUNC_INFO("SsfMngr::SendDeleteFile");
	unsigned char	buf[MAX_AMS_DESC_SIZE];
	OutBufferBe		b(buf);

	b << (unsigned char)AMS_FILE_DELETE << (unsigned char)reason;
	AmsQueue::GetInstance()->PostPayload(buf, b.GetBufLength());
}

/*************************************************
*
*************************************************/
void SsfMngr::WriteSize()
{
	AMS_DEBUG_DEFINE_FUNC_INFO("SsfMngr::WriteSize");

	int size = adapter_->FileSize(fileHandle_);
	unsigned char buf[2];

	adapter_->Seek(fileHandle_, HEADER_SIZE_OFFSET, SSF_SEEK_SET);
	adapter_->Write(fileHandle_, (char*)Char((short)size, buf), 2);
}

/************************************************************
*
************************************************************/
int SsfMngr::UpdateForwardTime()
{
	AMS_DEBUG_DEFINE_FUNC_INFO("SsfMngr::UpdateForwardTime");

	if( Config::GetInstance()->IsAmsForwardParams() )
	{
		return updateAMSForwardTime();
	}
	else
	{
		return updateConnectionWin();
	}
}
	
/************************************************************
*
************************************************************/
int SsfMngr::updateConnectionWin()
{
	AMS_DEBUG_DEFINE_FUNC_INFO("SsfMngr::updateConnectionWin");
	
	int            propertyLen = 12;
	unsigned char  WinProperty[12];
	GREGORIAN_DATE gDate;

	if(fileHandle_ == 0){
		AMS_DEBUG_ERROR(("in getSsfConnectionWin - there is no open file\n"));
		startConnWin_ = 0;
		return SSFAPI_ERROR;
	}

	if(adapter_->FileProperty(fileHandle_, SSF_FILE_NEXT_FORWARD_WINDOW_PROPERTY, &propertyLen, WinProperty)!= SSFAPI_OK){
		AMS_DEBUG_ERROR(("in getSsfConnectionWin failed\n"));
		startConnWin_ = 0;
		return SSFAPI_ERROR;
	}

	gDate.year            = SetShort((char*)WinProperty);
	gDate.month           = WinProperty[2];
	gDate.day             = WinProperty[3];
	gDate.hour            = SetLong((char*)WinProperty + 4);
	startConnWin_         = GetUtcFromGdate(&gDate);

	if(!startConnWin_)
		return SSFAPI_ERROR;

	return SSFAPI_OK;
}
/************************************************************
*
************************************************************/
int SsfMngr::updateAMSForwardTime()
{
	AMS_DEBUG_DEFINE_FUNC_INFO("SsfMngr::updateAMSForwardTime");
	
	unsigned long currTime = (unsigned long)AmsTimer::GetCurrTime();
	unsigned long forwardRecurrence = Config::GetInstance()->GetForwardRecurrence();
	unsigned long forwardStartTime  = Config::GetInstance()->GetForwardStartTime();
	unsigned long t1;
	
	if( forwardStartTime >= currTime ) // future or now
	{
		startConnWin_ = forwardStartTime;
	}
	else
	{
		forwardRecurrence = forwardRecurrence * SEC_PER_DAY;	/* Convert to Unix Time interval */
		t1 = currTime - forwardStartTime;						/* calc "time gone by" */
		t1 = startConnWin_ % forwardRecurrence;					/* calc last part of the last accumulate data interval */
		t1 = currTime - t1;										/* calc last start time */
		startConnWin_ = t1 + forwardRecurrence;					/* calc next start time */
	}

	return SSFAPI_OK;
}

/************************************************************
*
************************************************************/
long SsfMngr::getCardId()
{
	AMS_DEBUG_DEFINE_FUNC_INFO("SsfMngr::getCardId");

	return VerifierAdapter::GetInstance()->GetCardId();
}

/*************************************************
*
*************************************************/
long SsfMngr::GetLastForwardTime()
{
	AMS_DEBUG_DEFINE_FUNC_INFO("SsfMngr::GetLastForwardTime");

    long lastForwardTime = persistency_.ReadLastForwardTime();

	AMS_DEBUG_TRACE(("Last Forward was at :%d\n", lastForwardTime));

    return lastForwardTime;
}

/*************************************************
*
*************************************************/
void  SsfMngr::SetLastForwardTime(long time)
{
	AMS_DEBUG_DEFINE_FUNC_INFO("SsfMngr::SetLastForwardTime");
    
	persistency_.SaveForwardTime(time);

	AMS_DEBUG_TRACE(("Forward done time is :%d\n", time));
}

/*************************************************
*
*************************************************/
void SsfMngr::printFile(int fileHandle)
{
#ifdef AMS_DEBUG
	AMS_DEBUG_DEFINE_FUNC_INFO("***");

	char data[MAXFILESIZE];
	int size = adapter_->FileSize(fileHandle);

	//If default MAXFILESIZE is smaller than Config::maxFileSize_ 
	//   NOT all the file will be displayed

	if (size > MAXFILESIZE)	{
		size = MAXFILESIZE;
	}

	AMS_Memset(data, 0, MAXFILESIZE);
	adapter_->Seek(fileHandle, 0, SSF_SEEK_SET);
	adapter_->Read(fileHandle, data, &size);

	if (fileHandle == fileHandle_){
		AMS_DEBUG_TRACE(("========= printFile = %d =========\n", fileName_));
	}
	else{ 
		AMS_DEBUG_TRACE(("=== printFile persistentFile =====\n"));
	}
	AMS_DEBUG_RESET_BUF;
	for( int i = 0; i < size; i++ )
	{
		if( i != 0 )
		{
			if( ( i % 10 ) == 0 )
			{
				AMS_DEBUG_OUT_TRACE;
			}
			else
			{
				AMS_DEBUG_ADD_2_BUF(("-"));
			}
		}
		AMS_DEBUG_ADD_2_BUF(("%02x", data[i] & 0xFF));
	}
	AMS_DEBUG_OUT_TRACE;
	AMS_DEBUG_TRACE(("==================================\n"));
#endif

}
