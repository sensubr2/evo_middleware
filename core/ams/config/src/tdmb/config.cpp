#include <amsportinglayer/inc/System.h>
#include <config/inc/config.h>
#include <framework/inc/utils.h>
#include <framework/inc/scheduler.h>
#include <framework/inc/outBuffer.h>
#include <ssfmngr/inc/ssfMngr.h>
#include "configParams.h"
#include "amsDebug.h"
#include "amsQueue.h"

extern "C"{
#include "ssfapi.h"
}

/************************************************
*
************************************************/
Config* Config::GetInstance()
{
	static Config cfg;
	return &cfg;
}

/*********************************************************
* npCallback
*********************************************************/
void Config::npCallback(int , NP_ITEM_ACTION *nt)
{
	unsigned char eventType = 0;
	
	if(nt->name ==  (unsigned short)AMS_INPUT_NP)
		eventType = (unsigned char)NP_PARAM ;
	else if(nt->name == (unsigned short)AMS_FORWARD_SCHEMA_0)
		eventType = (unsigned char)FS_UPDATE;
	else return;

	unsigned char buf[MAX_AMS_DESC_SIZE];
	OutBufferBe b(buf);

	b << eventType
		<< (long) nt->action 
		<< nt->name 
		<< nt->usage_group 
		<< (long)nt->length;

	AmsQueue::GetInstance()->PostPayload(buf, b.GetBufLength());
}

/****************************************************
*
****************************************************/
Config::Config():
panelId_(DEFAULT_PANEL_ID),
minDuration_(DEFAULT_LIVE_DURATION),
playMinDuration_(DEFAULT_PLAY_DURATION),
speedMinDuration_(DEFAULT_SPEED_DURATION),
eventClass_(DEFAULT_EVENT_CLASS),
onceCallback_(ONCE_PER_CALLBACK_WINDOWS),
noSendEmptyFile_(NO_SEND_EMPTY_FILE),
maxFileSize_(MAXFILESIZE),
thresholdSize_(THRESHOLD_SIZE),
fillFileToMaxSize_(FILL_FILE_TO_MAX_SIZE)
{}

/************************************************
*
************************************************/
short Config::Init()
{
	ssf_ = SsfAdapter::GetInstance();
	ssf_->RegisterNativeClient((int)CLIENT_ID, Config::npCallback, IVGSSF, 0x0100,0x8102);
	unsigned short amsNp = AMS_INPUT_NP;
	
	GetNP(amsNp);
	
	return 0;
}


/************************************************
*
************************************************/
unsigned short Config::GetNP(unsigned short np)
{
	char npBuf[40];
	int len = 40;
	int rc = 0;
	unsigned short NPversion; //for Future usage

	AMS_Memset(npBuf, 0, len);

	rc = ssf_->NativeClientGetItem(CLIENT_ID, IVGSSF , np, &len, npBuf);

	if (rc !=  NP_OK){
		AMS_Debug(("AMS: GetNP failed rc = %d len = %d\n", rc, len));
		return 0;
	}

	AMS_Debug(("AMS: GetNP buffer rc = %d len = %d\n", rc, len));
	panelId_          = SetShort(npBuf);
	minDuration_      = SetShort(npBuf + 2);
	playMinDuration_  = SetShort(npBuf + 4);
	speedMinDuration_ = SetShort(npBuf + 6);
	eventClass_       = SetShort(npBuf + 8);
	NPversion		  =	SetShort(npBuf + 10);
	maxFileSize_	  = SetShort(npBuf + 12);	
	thresholdSize_	  = SetShort(npBuf + 14);	
	onceCallback_	  = SetShort(npBuf + 16);	
	noSendEmptyFile_  = SetShort(npBuf + 18);	

#ifdef AMS_DEBUG 
	printNP();
#endif

	return 0;
}

/************************************************
*
************************************************/
void Config::UpdateNp(const char *)
{

	char npBuf[40];
	int len = 40;
	int rc = 0;
    unsigned short panelNewVal = 0;
	AmsNotification notification = NO_NOTIFICATION;

	AMS_Memset(npBuf, 0, len);
	rc = ssf_->NativeClientGetItem(CLIENT_ID, IVGSSF , AMS_INPUT_NP, &len, npBuf);

	if (rc !=  NP_OK){
		AMS_Debug(("AMS: GetNP failed rc = %d len = %d\n", rc, len));
		return ;
	}

	if ((eventClass_ != SetShort(npBuf + 8))){
		notification = CHANGE_EVENT_CLASS;
	}

	panelNewVal = SetShort(npBuf);
	if ((panelId_ != panelNewVal)){
		if      ( panelId_ == 0)      notification = ADD_PANEL;
		else if (panelNewVal == 0 )   notification = REMOVE_PANEL;
			 else				      notification = CHANGE_PANEL;
	}

	panelId_          = panelNewVal;
	eventClass_       = SetShort(npBuf + 8);
	minDuration_      = SetShort(npBuf + 2);
	playMinDuration_  = SetShort(npBuf + 4);
	speedMinDuration_ = SetShort(npBuf + 6);

	SendToObservers(notification);

#ifdef AMS_DEBUG 
	printNP();
#endif
}

/************************************************
*
************************************************/
unsigned short Config::GetPanelId()
{
	AMS_Debug(("AMS: sample id = %d\n", panelId_));

	return panelId_;
}

/************************************************
*
************************************************/
unsigned short Config::GetMinDuration()
{
	AMS_Debug(("AMS: Min Duration = %d \n", minDuration_ ));
	if (minDuration_ < 5)
		return (short)DEFAULT_LIVE_DURATION;

	return minDuration_;
}

/************************************************
*
************************************************/
unsigned short Config::GetPlayMinDuration()
{
	if (playMinDuration_ < 2)
		return (short)DEFAULT_PLAY_DURATION;

	return playMinDuration_;
}

/************************************************
*
************************************************/
unsigned short Config::GetSpeedMinDuration()
{
	if (speedMinDuration_ < 2)
		return (short)DEFAULT_SPEED_DURATION;

	return speedMinDuration_;
}

/************************************************
*
************************************************/
unsigned short Config::GetEventClass()
{
	if (eventClass_ == 0)
		return (unsigned short)DEFAULT_EVENT_CLASS;

	return eventClass_;
}

/************************************************
*
************************************************/
void Config::printNP()
{
	AMS_Debug(("AMS: NP Params:\n" ));
	AMS_Debug(("sampleId_ = %d ", panelId_));
	AMS_Debug(("minDuration_ = %d ", minDuration_));
	AMS_Debug(("playMinDuration_ = %d ", playMinDuration_));
	AMS_Debug(("speedMinDuration_ = %d ", speedMinDuration_));
	AMS_Debug(("eventClass_ = %d \n", eventClass_));
}
