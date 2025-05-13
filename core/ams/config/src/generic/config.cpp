#include "System.h"
#include "config.h"
#include "utils.h"
#include "scheduler.h"
#include "outBuffer.h"
#include "ssfMngr.h"
#include "configParams.h"
#include "amsDebug.h"
#include "amsQueue.h"

extern "C"{
#include "ssfapi.h"
#include "xtv1_037.h"
}

AMS_DEBUG_DEFINE_FILE_INFO("config.cpp");
/************************************************
*
************************************************/
Config* Config::GetInstance()
{
	AMS_DEBUG_DEFINE_FUNC_INFO("Config::GetInstance");

	static Config cfg;
	return &cfg;
}

/*********************************************************
* npCallback
*********************************************************/
void Config::npCallback(int , NP_ITEM_ACTION *nt)
{
	AMS_DEBUG_DEFINE_FUNC_INFO("Config::npCallback");

	unsigned char eventType = 0;
	unsigned char buf[MAX_AMS_DESC_SIZE];
	OutBufferBe b(buf);

	AMS_DEBUG_TRACE(("nt->name = 0x%04X\n", nt->name));
	if( (nt->name >=  (unsigned short)AMS_NP_START_RANGE) && (nt->name < (unsigned short)AMS_NP_END_RANGE))
		eventType = (unsigned char)NP_PARAM ;
	else if( (nt->name == (unsigned short)AMS_FORWARD_SCHEMA) && ( !GetInstance()->IsAmsForwardParams() ) && ( !GetInstance()->IsAmsIntervalMethod() ) )
	{
		eventType = (unsigned char)FS_UPDATE;
	}
	else
		return;

	b << eventType
		<< nt->name 
		<< (long) nt->action 
		<< nt->usage_group  
		<< (long)nt->length;

	AmsQueue::GetInstance()->PostPayload(buf, b.GetBufLength());
}

/****************************************************
*
****************************************************/
Config::Config():
panelId_(DEFAULT_PANEL_ID),
liveMinDuration_(DEFAULT_LIVE_DURATION),
playMinDuration_(DEFAULT_PLAY_DURATION),
speedMinDuration_(DEFAULT_SPEED_DURATION),
eventClass_(DEFAULT_EVENT_CLASS),
maxFileSize_(MAXFILESIZE),
thresholdSize_(THRESHOLD_SIZE),
onceCallback_(ONCE_PER_CALLBACK_WINDOWS),
sendEmptyFile_(SEND_EMPTY_FILE),
fillFileToMaxSize_(FILL_FILE_TO_MAX_SIZE),
maxFilesNum_(MAXFILENAME),
amsForwardParams_(USE_AMS_FW_PARAMS),
#ifdef USE_AMS_INTERVAL_METHOD
amsIntervalMethod_(USE_AMS_INTERVAL_METHOD),
#else
amsIntervalMethod_(false),
#endif
signalLossDuration_(DEFAULT_SIGNAL_LOSS_DURATION),
recordMinDuration_(DEFAULT_RECORD_DURATION),
safetyValue_(SAFETY_VALUE),
timerInterval_(TIMER_INTERVAL),
forwardRecurrence_(TIMER_INTERVAL),
forwardStartTime_(0xffffffff),
isDtune_(DTUNE_IN_PROJECT),
NPlen_(0),
#ifdef ONE_THRESHOLD_CALLBACK_PER_DAY
oneThresholdCallBack_(true)
#else
oneThresholdCallBack_(false)
#endif
{}

/************************************************
*
************************************************/
short Config::Init()
{
	AMS_DEBUG_DEFINE_FUNC_INFO("Config::Init");

	AMS_DEBUG_TRACE(("Start\n"));
	if( SSF_GHOST_FILE_SOLUTION && IsAmsForwardParams() )
	{
		AMS_DEBUG_ERROR(("Illegal combination \"Ghost File SSF Solution\" and \"Permanent SSF Solution\"!!! Please change configuration!\n"));
		return 1;
	}
	ssf_ = SsfAdapter::GetInstance();
	if(NP_OK != ssf_->RegisterNativeClient((int)CLIENT_ID, Config::npCallback, IVGSSF, AMS_FORWARD_SCHEMA, AMS_NP_END_RANGE)){
		ssf_->RegisterNativeClient((int)CLIENT_ID, Config::npCallback, IVGSSF, AMS_NP_START_RANGE, AMS_NP_END_RANGE);
		ssf_->RegisterNativeClient((int)FS_CLIENT_ID, Config::npCallback, IVGSSF, AMS_FORWARD_SCHEMA, AMS_FORWARD_SCHEMA);
	}

	/* Remembering the quota space for first time once the STB is up and running */
	XQUOTA_GetFreeSizeInKB(XQUOTA_ID_NETWORK, &networkQuotaFreeSpace_ );
	XQUOTA_GetFreeSizeInKB(XQUOTA_ID_USER, &userQuotaFreeSpace_);

#ifdef AMS_DEBUG 
	printNP();
#endif

	for( unsigned short np = AMS_NP_START_RANGE; np < AMS_NP_END_RANGE; np++ )
	{
		GetNP( np );
	}

#ifdef AMS_DEBUG 
	printNP();
#endif	

	return 0;
}

/************************************************
*
************************************************/
unsigned short Config::GetNP(unsigned short np)
{
	AMS_DEBUG_DEFINE_FUNC_INFO("Config::GetNP");

	int len = NP_BUFF_LEN;
	char npBuf[ NP_BUFF_LEN ];
	int rc = 0;

	AMS_Memset(npBuf, 0, len);
	rc = ssf_->NativeClientGetItem(CLIENT_ID, IVGSSF , np, &len, npBuf);
	if (rc != NP_OK){
		AMS_DEBUG_TRACE(("NP [0x%04X] not found rc = %d len = %d\n", np, rc, len));
		return 0;
	}

	NPlen_ = len;
	if (np == AMS_CONFIGURATION_NP){
		AMS_DEBUG_TRACE(("AMS_CONFIGURATION_NP[0x%04X] len = %d\n", AMS_CONFIGURATION_NP, len));
		updateConfigurationNP(npBuf);
	}
	else if (np == AMS_TEST_NP){
		AMS_DEBUG_TRACE(("AMS_TEST_NP [0x%04X] len = %d\n", np, len));
		updateTestNP(npBuf);
	}
	else if (np == AMS_FORWARD_NP){
		AMS_DEBUG_TRACE(("AMS_FORWARD_NP [0x%04X] len = %d\n", np, len));
		updateForwardNP(npBuf);
	}

	return 0;
}

/************************************************
*
************************************************/
void Config::UpdateNp(const char *des)
{
	AMS_DEBUG_DEFINE_FUNC_INFO("Config::UpdateNp");

	unsigned short panelNewVal = 0;
	AmsNotification notification = NO_NOTIFICATION;
	AmsNotification forward_notification = NO_NOTIFICATION;
	char npBuf[40];
	int len = 40;
	int rc = 0;
	unsigned short NpName = SetShort(des + 1);

	AMS_Memset(npBuf, 0, len);

	rc = ssf_->NativeClientGetItem(CLIENT_ID, IVGSSF , NpName, &len, npBuf);

	if (rc !=  NP_OK){
		AMS_DEBUG_ERROR(("NP [0x%04X] failed rc = %d len = %d\n", NpName, rc, len));
		return ;
	}
	NPlen_ = len;

	if( NpName == AMS_CONFIGURATION_NP )
	{
		if (len >= 16)
		{
			if (forwardRecurrence_ != SetLong(npBuf + 12))
			{
				forward_notification = CHANGE_FORWARD_PARAMS;
				AMS_DEBUG_TRACE(("CHANGE_FORWARD_PARAMS\n"));
			}
		}
		if( !IsEventClassEqual( eventClass_, SetShort(npBuf + 8) ) )
		{
			notification = CHANGE_EVENT_CLASS;
			AMS_DEBUG_TRACE(("CHANGE_EVENT_CLASS\n"));
		}

		panelNewVal = SetShort(npBuf);
		if( panelId_ != panelNewVal )
		{
			if( panelId_ == 0 )
			{
				notification = ADD_PANEL;
				AMS_DEBUG_TRACE(("ADD_PANEL\n"));
			}
			else if( panelNewVal == 0 )
			{
				notification = REMOVE_PANEL;
				AMS_DEBUG_TRACE(("REMOVE_PANEL\n"));
			}
			else
			{
				notification = CHANGE_PANEL;
				AMS_DEBUG_TRACE(("CHANGE_PANEL\n"));
			}
		}
		updateConfigurationNP(npBuf);
		SendToObservers(notification);

		if(forward_notification != NO_NOTIFICATION)
		{
			SendToObservers(forward_notification);
		}
	}
	else if (NpName == AMS_TEST_NP)
	{
		updateTestNP(npBuf);
	}
	else if (NpName == AMS_FORWARD_NP)
	{
		if( updateForwardNP(npBuf) )
		{
			notification = CHANGE_FORWARD_PARAMS;
			AMS_DEBUG_TRACE(("CHANGE_FORWARD_PARAMS\n"));
			SendToObservers(notification);
		}
		else
		{
			AMS_DEBUG_ERROR(("CHANGE_FORWARD_PARAMS invalid data, not updated params\n"));
		}
	}

#ifdef AMS_DEBUG 
	printNP();
#endif
}

/************************************************
*
************************************************/
void Config::updateConfigurationNP(char *npBuf)
{
	AMS_DEBUG_DEFINE_FUNC_INFO("Config::updateConfigurationNP");

	panelId_          = SetShort(npBuf);
	liveMinDuration_ = SetShort(npBuf + 2);
	if (liveMinDuration_ < 5){ 
		liveMinDuration_ = DEFAULT_LIVE_DURATION;
	}

	playMinDuration_ =  SetShort(npBuf + 4);
	if (playMinDuration_ < 2){
		playMinDuration_ = DEFAULT_PLAY_DURATION;
	}

	speedMinDuration_ = SetShort(npBuf + 6);
	if (speedMinDuration_ < 2) {
		speedMinDuration_ = DEFAULT_SPEED_DURATION;
	}

	eventClass_	= SetShort(npBuf + 8);
	if( IsEventClassEqual( eventClass_, 0 ) )
	{
		eventClass_ = DEFAULT_EVENT_CLASS;
	}

	if (NPlen_ < 12)
		return;

	sendEmptyFile_ = SetShort(npBuf + 10);
	if (sendEmptyFile_ > 1) 
		sendEmptyFile_ = SEND_EMPTY_FILE;

	if(IsAmsIntervalMethod())
	{
		if (NPlen_ < 16)
		{
			AMS_DEBUG_ERROR(("AMS forward Interval method - incorrect NP length = %d!!!\n", NPlen_ ));
			return;
		}
		forwardRecurrence_ = SetLong(npBuf + 12);
		if(forwardRecurrence_ == 0)
		{
			forwardRecurrence_ = TIMER_INTERVAL;
		}
	}
}

/************************************************
*
************************************************/
void Config::updateTestNP(char* npBuf)
{
	AMS_DEBUG_DEFINE_FUNC_INFO("Config::updateTestNP");

	// AMS buffer size = THRESHOLD_SIZE * 10;

	maxFileSize_ = SetShort(npBuf + 2);
	if ((maxFileSize_ < 100) || (maxFileSize_ > (unsigned short)THRESHOLD_SIZE * 9)){
		maxFileSize_ = MAXFILESIZE;
	}

	thresholdSize_ = SetShort(npBuf + 4);
	if (thresholdSize_ < 100){
		thresholdSize_ = THRESHOLD_SIZE;
	}
	if (thresholdSize_ == 0xFFFF){  // 0xFFFF cancel threshold option
		thresholdSize_ = 0;
	}

	if (thresholdSize_ > (unsigned short)THRESHOLD_SIZE * 5){
		thresholdSize_ = THRESHOLD_SIZE;
	}

	onceCallback_ = SetShort(npBuf + 6);
	if ((onceCallback_ == 0) || (onceCallback_ > 2)){ 
		onceCallback_ = ONCE_PER_CALLBACK_WINDOWS;
	}
	else{
		onceCallback_ -=1;
	}

	sendEmptyFile_ = SetShort(npBuf + 8);
	if ((sendEmptyFile_ == 0) || (sendEmptyFile_ > 2)){ 
		sendEmptyFile_ = SEND_EMPTY_FILE;
	}
	else{
		sendEmptyFile_ -=1;
	}

	fillFileToMaxSize_ = SetShort(npBuf + 10);
	if ((fillFileToMaxSize_ == 0) || (fillFileToMaxSize_ > 2)){ 
		fillFileToMaxSize_ = FILL_FILE_TO_MAX_SIZE;
	}
	else{
		fillFileToMaxSize_ -=1;
	}

	maxFilesNum_ = SetShort(npBuf + 12);
	if ((maxFilesNum_ < 2) || (maxFilesNum_ > ((unsigned short)MAXFILENAME * 2))){
		maxFilesNum_ = MAXFILENAME;
	}
}

/************************************************
*
************************************************/
bool Config::updateForwardNP(char *npBuf)
{
	if( 1 != npBuf[ 0 ] ) /* Version */
		return false;

	forwardStartTime_ = SetLong(npBuf + 1);
	forwardRecurrence_ = npBuf[ 5 ];
	return true;
}

/************************************************
* print NP
************************************************/
void Config::printNP()
{
	AMS_DEBUG_DEFINE_FUNC_INFO("***");

	AMS_DEBUG_TRACE(("======== NP 0x%04X Params: ========\n", AMS_CONFIGURATION_NP ));
	AMS_DEBUG_TRACE(("sampleId_ = %d \n",			panelId_));
	AMS_DEBUG_TRACE(("minDuration_ = %d\n",			liveMinDuration_));
	AMS_DEBUG_TRACE(("playMinDuration_ = %d\n",		playMinDuration_));
	AMS_DEBUG_TRACE(("speedMinDuration_ = %d\n",	speedMinDuration_));
	AMS_DEBUG_TRACE(("eventClass_ = 0x%04X(%d)\n",	eventClass_, eventClass_));
	AMS_DEBUG_TRACE(("SendEmptyFile   =  %d\n"     , sendEmptyFile_));
	if( IsAmsForwardParams() )
	{
		AMS_DEBUG_TRACE(("forwardStartTime_ = %d \n"  ,forwardStartTime_));
		AMS_DEBUG_TRACE(("forwardRecurrence_ = %d \n" ,forwardRecurrence_));
	}
	if( IsAmsIntervalMethod() )
	{
		AMS_DEBUG_TRACE(("forwardInterval_ = %d \n"  ,forwardRecurrence_));

	}
#ifndef DEBUG_PRINT_NP_WITHOUT_TEST_NP
	AMS_DEBUG_TRACE(("======== TEST NP Params: =========\n" ));
	AMS_DEBUG_TRACE(("maxFileSize = %d,minimum val = 100,maximum val = %d\n"   , maxFileSize_, THRESHOLD_SIZE * 9));
	AMS_DEBUG_TRACE(("thresholdSize = %d,minimum val = 100,maximum val = %d\n "   , thresholdSize_, THRESHOLD_SIZE * 5));
	AMS_DEBUG_TRACE(("onceCallback = %d , default = %d\n"   , onceCallback_, ONCE_PER_CALLBACK_WINDOWS));
	AMS_DEBUG_TRACE(("SendEmptyFile   = %d , default = %d\n"     , sendEmptyFile_, SEND_EMPTY_FILE));
	AMS_DEBUG_TRACE(("fillFileToMaxSize = %d, default = %d\n "   , fillFileToMaxSize_, FILL_FILE_TO_MAX_SIZE));
	AMS_DEBUG_TRACE(("maxFilesNum = %d, minimum val = 2, maximum val = %d  \n", maxFilesNum_, MAXFILENAME * 2));
#endif /* WITHOUT_TEST_NP */
	AMS_DEBUG_TRACE(("==================================\n" ));
}
