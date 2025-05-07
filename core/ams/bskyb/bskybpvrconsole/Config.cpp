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
}


/*********************************************************
* npCallback
*********************************************************/
void Config::npCallback(int , NP_ITEM_ACTION *nt)
{
	unsigned char eventType = 0;

	if((nt->name ==  PANEL_ID_NP) || (nt->name  == MIN_DURATION_NP))
		eventType = (unsigned char)NP_PARAM;

	else if(nt->name == (unsigned short)AMS_FORWARD_SCHEMA)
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
panelId_(0),
minDuration_(0),
playMinDuration_(0),
speedMinDuration_(0),
eventClass_(0),
onceCallback_(ONCE_PER_CALLBACK_WINDOWS),
noSendEmptyFile_(NO_SEND_EMPTY_FILE),
maxFileSize_(MAXFILESIZE),
thresholdSize_(THRESHOLD_SIZE),
fillFileToMaxSize_(FILL_FILE_TO_MAX_SIZE)
{

}

/************************************************
*
************************************************/
Config* Config::GetInstance()
{
	static Config cfg;
	return &cfg;
}

/************************************************
*
************************************************/
short  Config::Init()
{
	ssf_ = SsfAdapter::GetInstance();
	ssf_->RegisterNativeClient((int)CLIENT_ID, Config::npCallback, IVGSSF, 0x0100,0x8102);

	unsigned short pannelNp = (unsigned short)PANEL_ID_NP;
	unsigned short MinDurationNp = (unsigned short)MIN_DURATION_NP;

	panelId_     = GetNP(pannelNp);
	minDuration_ = GetNP(MinDurationNp);

	return 0;
}

/************************************************
*
************************************************/
unsigned short Config::GetNP(unsigned short name)
{
	char npBuf[1];
	int len = 1;
	short rc = 0;

	AMS_Debug(("AMS: Get NP name = 0x%04X\n", name));

	rc = ssf_->NativeClientGetItem(CLIENT_ID, IVGSSF , name, &len, npBuf);

	if (rc != NP_OK){
		AMS_Debug(("AMS: NPNativeClientGetItem failed rc = %d\n", rc));
		return 0;
	}

	AMS_Debug(("AMS: NPNativeClientGetItem NP name = 0x%04X, value = %d\n", name, npBuf[0]));

	return (unsigned short)npBuf[0];
}

/************************************************
*
************************************************/
void Config::UpdateNp(const char *des)
{
	AmsNotification notification = NO_NOTIFICATION;

	unsigned short npName = SetShort((des + 5));

	unsigned short npVal = GetNP(npName);

	AMS_Debug(("AMS: In update NP np name = %d np value = %d\n", npName, npVal));

	switch(npName){
	 case EVENT_CLASS_NP:
		 if(eventClass_ ==  npVal){
			 AMS_Debug(("AMS: event class Is does not changed \n"));
			 return;
			}
		 eventClass_ = npVal;
		 notification = CHANGE_EVENT_CLASS;
		 break;
	 case PANEL_ID_NP:
		 AMS_Debug(("AMS: PANEL_ID_NP arrived\n"));
		 if(panelId_ ==  npVal){
			 AMS_Debug(("AMS: Panel Is does not changed \n"));
			 return;
		 }
		 if ( panelId_ == 0)     notification = ADD_PANEL;
		 else if (npVal == 0 )   notification = REMOVE_PANEL;
		 else               notification = CHANGE_PANEL;

		 panelId_ = npVal;
		 break;
	 case MIN_DURATION_NP:
		 minDuration_ = npVal;
		 break;
	 case SPEED_MIN_DURATION_NP:
		 speedMinDuration_ = npVal;
		 break;
	 default:
		 break;
	}
	if (notification)
		SendToObservers(notification);
}

/************************************************
*
************************************************/
unsigned short Config::GetPanelId()
{
	AMS_Debug(("AMS: panel id = %d\n", panelId_));

	return panelId_;
}

/************************************************
*
************************************************/
unsigned short Config::GetMinDuration()
{
	AMS_Debug(("AMS: Min Duration = %d \n", minDuration_ ));

	if (minDuration_ < 5 )
		return DEFAULT_LIVE_DURATION;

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
		return (short)DEFAULT_EVENT_CLASS;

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

