#include "System.h"
#include "Timer.h"
#include "headersCompactor.h"
#include "ssfMngr.h"
#include "ssfAdapter.h"
#include "VerifierAdapter.h"
#include "scheduler.h"
#include "utils.h"
#include "config.h"
#include "outRecords.h"
#include "outBuffer.h"
#include "amsQueue.h"
#include "amsDebug.h"

static char IsInConnectionWin = 0;

#ifndef CUSTOM_AMS_RANDOMIZATION_INTERVAL
#define AMS_RANDOMIZATION_INTERVAL 0
#endif



AMS_DEBUG_DEFINE_FILE_INFO("ssfMngr.cpp");
/************************************************
*
************************************************/
#define DAY_24					86400	/* 86400sec per day_24 = 60sec * 60min * 24h */
#define HYSTERIA_SAFETY_FACTOR	5*60	/* +15 min = 15min * 60sec */
#define FORWARD_TIMER_INTERVAL  15*60   /* 50 inutes */

SsfMngr::SsfMngr():
fileHandle_(0),
fileName_(0),
ghostFileHandle_(0),
ghostFileName_(0),
InitTimeStamp_(0),
Initsys_(0),
SsfCallbackHandle_(0)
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
void SsfMngr::ForwardArrived(const char *des)
{
	AMS_DEBUG_DEFINE_FUNC_INFO("SsfMngr::ForwardArrived");
	/* Ghost file. CQ075540: AMS daily callback does not work */
	int		session_type;

	session_type = (int)SetLong( des + 1 );
	/* END_of Ghost file */
	AMS_DEBUG_TRACE(("Stop forward timer\n"));
    Scheduler::GetInstance()->StopTimer(GHOST_FILE_TIMER ,0 );


	AMS_DEBUG_TRACE(("start\n"));
	if (Config::GetInstance()->GetPanelId() == 0)
	{
		return;
	}
	/* Ghost file. CQ075540: AMS daily callback does not work */
	switch( session_type )
	{
	case SSF_NC_REGULAR_SESSION_TYPE:
		IsFileOpen();
		Close();
		setDoForwad();
		break;
	case SSF_NC_HEADEND_REQUESTED_SESSION_TYPE:
		/* END_of Ghost file */
		OpenGhost();
		IsFileOpen();
		Close();
		setDoForwad();
		/* Ghost file. CQ075540: AMS daily callback does not work */
		OpenGhost();
		break;
	case SSF_NC_IMMEDIATE_SESSION_TYPE:
		OpenGhost();
		break;
	}
	/* END_of Ghost file */

	AMS_DEBUG_TRACE(("return OK\n"));
}

/************************************************
*
************************************************/
/* Ghost file. CQ075540: AMS daily callback does not work */
void SsfMngr::CloseSsfSession(const char *)
{
	AMS_DEBUG_DEFINE_FUNC_INFO("SsfMngr::CloseSsfSession");
    AMS_DEBUG_TRACE(("AMS: SsfMngr::CloseSsfSession() start\n"));
	if (Config::GetInstance()->GetPanelId() == 0)
	{
		return;
	}

	//des = des; /* no warn */
       AMS_DEBUG_TRACE(("AMS: StartTimer for HYSTERIA_SAFETY_FACTOR Sec\n"));
	Scheduler::GetInstance()->StartTimer( HYSTERIA_SAFETY_FACTOR, GHOST_FILE_TIMER ,0 );
}

/************************************************
*
************************************************/
int SsfMngr::OpenGhost()
{
	AMS_DEBUG_DEFINE_FUNC_INFO("SsfMngr::OpenGhost");

	int rc   = SSFAPI_OK;
	unsigned char buf[ HEADER_SIZE ];
	OutBufferBe b(buf);

	AMS_DEBUG_TRACE(("Stop forwared Timer\n"));
    Scheduler::GetInstance()->StopTimer(GHOST_FILE_TIMER ,0 );

	ghostFileName_ = PersistData::GetPersistentFileName() + 1;

	if( Config::GetInstance()->GetPanelId() == 0 )
	{
		ghostFileHandle_ = 0;
		ghostFileName_ = 0;
		return SSFAPI_ERROR;
	}

	if( 0 == ghostFileHandle_ )
	{
		rc = adapter_->Open( ghostFileName_, SSF_OPEN_EXISTING, &ghostFileHandle_ );
		
		if( rc != SSFAPI_OK )
		{
			/* create new file */
			rc = adapter_->Open( ghostFileName_, SSF_CREATE_ALWAYS, &ghostFileHandle_ );
			if( rc != SSFAPI_OK )
			{
				ghostFileHandle_ = 0;
				ghostFileName_ = 0;
				AMS_DEBUG_ERROR(("Create/open ghost file. rc is: %d!!!\n",rc));
				return SSFAPI_ERROR;
			}
		}
		adapter_->Seek(ghostFileName_, 0, SSF_SEEK_SET);
		/* set header */
		b << (unsigned char)HEADER  
			<< (unsigned char)LOG_FORMAT_VERSION  
			<< (unsigned char)HEADER_FLAG
			<< VerifierAdapter::GetInstance()->GetCardId();
		b << (unsigned char)CLIENT
			<< AmsTimer::GetCurrTime()
			<< Config::GetInstance()->GetPanelId() ;
		b << Config::GetInstance()->GetEventClass();

		rc = adapter_->Write( ghostFileHandle_, (char*)buf, b.GetBufLength() );
		if( rc != SSFAPI_OK )
		{
			adapter_->Close(ghostFileHandle_, SSF_CLOSE_AND_DELETE);
			ghostFileHandle_ = 0;
			ghostFileName_ = 0;
			AMS_DEBUG_ERROR(("Write to Ghost file failed rc = %d\n", rc));
			return SSFAPI_ERROR;
		}
		AMS_DEBUG_TRACE(("OpenGhost[%d:%d]\n", ghostFileName_, ghostFileHandle_));
	}
	/* end */
	return SSFAPI_OK;
}

int SsfMngr::CloseGhost()
{
	AMS_DEBUG_DEFINE_FUNC_INFO("SsfMngr::CloseGhost");
	int rc   = SSFAPI_OK;

	if (ghostFileHandle_ == 0)
	{
		rc = OpenGhost();
		if (rc != SSFAPI_OK) 
		{
			AMS_DEBUG_ERROR(("in CloseGhost function OpenGhost[%d:%d] faild - rc = %d\n", ghostFileName_, ghostFileHandle_, rc));
			Scheduler::GetInstance()->StartTimer( HYSTERIA_SAFETY_FACTOR, GHOST_FILE_TIMER ,0 );
			return SSFAPI_ERROR;
		}
	}

	if (isDuringConnectionWindows() == 0)
	{
		IsInConnectionWin = 0;
		rc  = adapter_->Close( ghostFileHandle_, SSF_CLOSE );
		if (rc != SSFAPI_OK) 
		{
			AMS_DEBUG_ERROR(("CloseGhost faild, rc = %d\n", rc));
			Scheduler::GetInstance()->StartTimer( HYSTERIA_SAFETY_FACTOR, GHOST_FILE_TIMER ,0 );
			return SSFAPI_ERROR;
		}
		AMS_DEBUG_TRACE(("CloseGhost[%d:%d] rc = %d\n", ghostFileName_, ghostFileHandle_, rc));
		ghostFileHandle_ = 0;
		return SSFAPI_OK;
	}


	AMS_DEBUG_TRACE(("StartTimer for FORWARD_TIMER_INTERVAL Sec\n"));
	IsInConnectionWin = 1;
	Scheduler::GetInstance()->StartTimer( FORWARD_TIMER_INTERVAL, GHOST_FILE_TIMER ,0 );
    
	return SSFAPI_OK;
}

long SsfMngr::isDuringConnectionWindows()
{
	AMS_DEBUG_DEFINE_FUNC_INFO("SsfMngr::isDuringConnectionWindows");
    /* The function return 1 if AMS now in connection windows and 0 */

	int            propertyLen = 12;
	unsigned char  WinProperty[12];
	GREGORIAN_DATE gDate;
	unsigned long  startConnWin = 0;
	unsigned long  CurrTime     = 0;


	if(ghostFileHandle_ == 0){
		AMS_DEBUG_ERROR(("there is no open file\n"));
	    return 1; /* unknown state assume that this is connection windows */
	}

	if(adapter_->FileProperty(ghostFileHandle_, SSF_FILE_NEXT_FORWARD_WINDOW_PROPERTY, &propertyLen, WinProperty)!= SSFAPI_OK){
		AMS_DEBUG_ERROR(("failed to get time \n"));
		return 1;
	}

	gDate.year            = SetShort((char*)WinProperty);
	gDate.month           = WinProperty[2];
	gDate.day             = WinProperty[3];
	gDate.hour            = SetLong((char*)WinProperty + 4);
	startConnWin          = GetUtcFromGdate(&gDate);
	CurrTime              = (unsigned long )(AmsTimer::GetCurrTime());

   if(startConnWin > CurrTime){ 
	   AMS_DEBUG_TRACE(("isDuringConnectionWindows = false \n"));
		return 0; /* not In connection windows*/
   }

    AMS_DEBUG_TRACE(("isDuringConnectionWindows = true \n"));
	return 1;/* if start connection windows passed the AMS In connection windows*/
}
/* END_of Ghost file */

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

	AMS_DEBUG_TRACE(("start\n"));
	Close(false, SSF_CLOSE_AND_DELETE, false);

	/* for ghost file */
	Scheduler::GetInstance()->StopTimer(GHOST_FILE_TIMER ,0 );
	
	if( 0 != ghostFileName_ )
	{
		if( 0 != ghostFileHandle_ )
			adapter_->Close(ghostFileHandle_, SSF_CLOSE_AND_DELETE);
		else
			adapter_->Delete(ghostFileName_);
		AMS_DEBUG_TRACE(("change sample, delete ghost file [%d:%d]\n", ghostFileName_, ghostFileHandle_));
		ghostFileHandle_ = 0;
		ghostFileName_ = 0;
	}
	/* end of ghost file */

	for (int i = 0 ; i < (Config::GetInstance()->GetMaxFilesNum()) ; i ++){
		adapter_->Delete(deleteFile);
		deleteFile ++;
	}

	if (Config::GetInstance()->GetPanelId() == 0){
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

	AMS_DEBUG_TRACE(("SSF_2 start\n"));
	/* Register callback */
	adapter_->RegisterForwardCallback( (void*)SsfMngr::forwardCallback,
		&SsfCallbackHandle_ );
	Open();
}

/******************************************************* **
* forwardCallback
*********************************************************/
unsigned short SsfMngr::forwardCallback(int handle, int session_state,
										unsigned char *desc, int desc_length)
{
	AMS_DEBUG_DEFINE_FUNC_INFO("SsfMngr::forwardCallback");

	unsigned char	eventType = PREPARE_FORWARD;
	int				retries;
	int				retries_left;
	long			session_type = 0;
	int				length;
	char*			p;
	/* Ghost file. CQ075540: AMS daily callback does not work */
	long			start_time = -1;
	long			end_time = -1;
	/* END_of Ghost file */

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
		/* ignore */
		/*	AMS_DEBUG_TRACE(("SSF_NC_CLOSE_SESSION_STATE ignore\n"));
		return SSFAPI_OK; */
		/* Ghost file. CQ075540: AMS daily callback does not work */
		eventType = CLOSE_SSF_SESSION;
		break;
		/* END_of Ghost file */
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
				/* error? */
				return SSFAPI_ERROR;
			}
			p = (char*)&desc[ offset + 2 ];
			session_type = (int)SetLong( p );
			switch( session_type )
			{
			case SSF_NC_IMMEDIATE_SESSION_TYPE:
				if( session_state == SSF_NC_OPEN_SESSION_STATE )
				{
					eventType = HEADEND_REQUESTED_SESSION;
				}
				/* ignore */
				/*				AMS_DEBUG_TRACE(("SSF_NC_IMMEDIATE_SESSION_TYPE ignore\n"));
				return SSFAPI_OK; */
				/* Ghost file. CQ075540: AMS daily callback does not work */
				break;
				/* END_of Ghost file */
			case SSF_NC_REGULAR_SESSION_TYPE:
				if(session_state == SSF_NC_OPEN_SESSION_STATE){
					if(IsInConnectionWin == 1)
			     	{
					AMS_DEBUG_TRACE(("Err twice SSF_NC_REGULAR_SESSION_TYPE in same windows \n"));
					return SSFAPI_OK;
				    }
				    IsInConnectionWin = 1;
				}
				break;
			case SSF_NC_HEADEND_REQUESTED_SESSION_TYPE:
				AMS_DEBUG_TRACE(("SSF_NC_HEADEND_REQUESTED_SESSION_TYPE\n"));
				if( session_state == SSF_NC_OPEN_SESSION_STATE )
				{
					eventType = HEADEND_REQUESTED_SESSION;
				}
				break;
			default: 
				break;
			}
			break;
		case SSF_NC_SESSION_WINDOW_DESC_TAG:
			/* 0x04 0x08 0x00002020 0x00002040 */
			/* SSF_NC_SESSION_WINDOW_DESC_TAG descriptor_length start_time end_time */
			/* Ghost file. CQ075540: AMS daily callback does not work */
			if( length < 0x08 )
			{
				AMS_DEBUG_ERROR(("SSF_NC_SESSION_WINDOW_DESC_TAG descriptor_length = %d\n", length));
				/* error? */
				return SSFAPI_ERROR;
			}
			p = (char*)&desc[ offset + 2 ];
			start_time = SetLong( p );
			p = (char*)&desc[ offset + 6 ];
			end_time = SetLong( p );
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

	unsigned char buf[MAX_AMS_DESC_SIZE];
	OutBufferBe b(buf);

	/*	b << eventType; */
	/* Ghost file. CQ075540: AMS daily callback does not work */
	b << eventType /* PREPARE_FORWARD, CLOSE_SSF_SESSION, HEADEND_REQUESTED_SESSION)*/
		<< session_type /* SSF_NC_IMMEDIATE_SESSION_TYPE, SSF_NC_REGULAR_SESSION_TYPE, SSF_NC_HEADEND_REQUESTED_SESSION_TYPE */
		<< start_time
		<< end_time;
	AMS_DEBUG_TRACE(("eventType [0x%08X] session_type [0x%08X], start_time [0x%08X], end_time [0x%08X]\n", eventType, session_type, start_time, end_time));
	/* END_of Ghost file */

	/*	AMS_DEBUG_TRACE(("SsfMngr::forwardCallback() eventType [0x%08X]\n", eventType)); */
	AMS_DEBUG_TRACE(("eventType [0x%08X]\n", eventType));
	AmsQueue::GetInstance()->PostPayload(buf, b.GetBufLength());
	return SSFAPI_OK;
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
		return 0;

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

	/* int rc   = 0; */
	AmsNotification openType = OPEN_FILE;

	if(!prepareOpenFile()) return SSFAPI_ERROR;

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

	if( adapter_->FileSize(fileHandle_) < HEADER_SIZE )
	{
		AMS_DEBUG_TRACE(("Delete file , file_size < HEADER_SIZE\n"));
		adapter_->Close(fileHandle_, SSF_CLOSE_AND_DELETE);
		fileHandle_ = 0;
		return SSFAPI_ERROR;
	}

	adapter_->Flush(fileHandle_);

	/* Ghost file. CQ075540: AMS daily callback does not work */
	if( ( ghostFileHandle_ == 0 ) && ( ghostFileName_ == 0 ) )
	{
		OpenGhost();
		CloseGhost();
	}
	/* END_of Ghost file */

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
		adapter_->Close(fileHandle_,SSF_CLOSE_AND_DELETE);
		fileHandle_ = 0;
		return SSFAPI_ERROR;
	}

	if(Config::GetInstance()->GetFillFileToMaxSize() == 0){
		Close(false,SSF_CLOSE,false);
		fileHandle_ = 0;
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
	for (int i=0; i < recordLen ; i++ )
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
void SsfMngr::Close(bool openNew, unsigned short mode, bool write_eof)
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

	adapter_->Close(fileHandle_, mode);
	fileHandle_ = 0;

	if (openNew) Open();
}

/*************************************************
*
*************************************************/
void SsfMngr::Forward()
{
	AMS_DEBUG_DEFINE_FUNC_INFO("SsfMngr::Forward");

	int i = 1;
	setDoForwad();
	long name = GetPreviousFileName(fileName_);
	while ((adapter_->RequestImmediateForward(name, AMS_RANDOMIZATION_INTERVAL)!= SSFAPI_OK) && (i++ < (Config::GetInstance()->GetMaxFilesNum()))){
		name = GetPreviousFileName(name);
	}
}

/*************************************************
*
*************************************************/
void SsfMngr::setDoForwad()
{
	AMS_DEBUG_DEFINE_FUNC_INFO("SsfMngr::setDoForwad");

	int handle;
	unsigned short mode = SSF_CLOSE;
	long num = 0;

	if (!(Config::GetInstance()->OnceCalbackPerPeriod()))
		return;
	AMS_DEBUG_TRACE(("start\n")); 
	for (long i = 1; i <= (Config::GetInstance()->GetMaxFilesNum()) ; i ++){
		handle = 0;
		mode = SSF_CLOSE;
		if(adapter_->Open(i , SSF_OPEN_EXISTING, &handle) == SSFAPI_OK){
			adapter_->SetForwardMode(handle, SSF_DO_FORWARD, SSF_FLAGS_UNCHANGED);
			if((!(Config::GetInstance()->SendEmptyFile())) && (adapter_->FileSize(handle) <= HEADER_SIZE)){
				mode = SSF_CLOSE_AND_DELETE;
			}
			else {
				num++;
			}
			adapter_->Close(handle, mode);
			
		   	AMS_DEBUG_TRACE(("File %d set to forward mode\n", i));
		}
	}
	AMS_DEBUG_TRACE(("%d files ready to forward!\n", num));
}

/*************************************************
*
*************************************************/
void SsfMngr::checkFileState()
{
	AMS_DEBUG_DEFINE_FUNC_INFO("SsfMngr::checkFileState");

	long currentTime;
	if (this->inThresholdSession_)
	{
		if (adapter_->FreeSpace(fileHandle_) >= Config::GetInstance()->GetThresholdSize())
		{
			this->inThresholdSession_ = false;
		}
	}
	else 
	{
		if (adapter_->FreeSpace(fileHandle_) < Config::GetInstance()->GetThresholdSize()) 
		{
			currentTime = AmsTimer::GetCurrTime();
			if (Config::GetInstance()->OneThresholdCallback() && currentTime-lastThresholdForward_ < DAY_24)
			{
				AMS_DEBUG_TRACE(("Not requesting threshold Forward because already requested one today.\n"));
			}
			else
			{
				this->lastThresholdForward_ = currentTime;
				this->inThresholdSession_ = true;
				Forward();
			}
		}
	}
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
	else name = 1;

	return name;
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
long SsfMngr::getCardId()
{
	AMS_DEBUG_DEFINE_FUNC_INFO("SsfMngr::getCardId");

	return VerifierAdapter::GetInstance()->GetCardId();
}

/*************************************************
*
*************************************************/
#ifdef AMS_DEBUG
void SsfMngr::printFile(int fileHandle)
{
	AMS_DEBUG_DEFINE_FUNC_INFO("***");

	//If default MAXFILESIZE is smaller than Config::maxFileSize_ 
	//   NOT all the file will be displayed

	char data[MAXFILESIZE];
	int size = adapter_->FileSize(fileHandle);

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
	for( int i = 0; i <= size; i++ )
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
}
#else
void SsfMngr::printFile(int ){}
#endif


