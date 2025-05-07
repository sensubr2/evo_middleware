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
panelId_(0),
liveMinDuration_(DEFAULT_LIVE_DURATION),
playMinDuration_(DEFAULT_PLAY_DURATION),
speedMinDuration_(DEFAULT_SPEED_DURATION),
eventClass_(DEFAULT_EVENT_CLASS),
maxFileSize_(MAXFILESIZE),
thresholdSize_(THRESHOLD_SIZE),
onceCallback_(ONCE_PER_CALLBACK_WINDOWS),
SendEmptyFile_(SEND_EMPTY_FILE),
fillFileToMaxSize_(FILL_FILE_TO_MAX_SIZE),
maxFilesNum_(MAXFILENAME)
{}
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

	panelId_         = GetNP(pannelNp);
	liveMinDuration_ = GetNP(MinDurationNp);

	if (liveMinDuration_ < 5)
		liveMinDuration_ = (unsigned short)DEFAULT_LIVE_DURATION;
	
	return 0;
}

/************************************************
*
************************************************/
unsigned short Config::GetNP(unsigned short name)
{
	char npBuf[1];
	int len = 1;
	int rc = 0;

	AMS_Debug(("AMS: Get NP name = 0x%04X\n", name));

	rc = ssf_->NativeClientGetItem(CLIENT_ID, IVGSSF , name, &len, npBuf);
	
	if (rc != NP_OK){
		AMS_Debug(("AMS: NPNativeClientGetItem failed rc = %d\n", rc));
		return 0;
	}
    
	AMS_Debug(("AMS: NPNativeClientGetItem NP name = 0x%04X, value = %d\n", name , npBuf[0]));

	return (unsigned short)npBuf[0];
}

/************************************************
*
************************************************/
void Config::UpdateNp(const char *des)
{
	AmsNotification notification = NO_NOTIFICATION;

	unsigned short npName = SetShort((des + 1));
	
	unsigned short npVal = GetNP(npName);

	AMS_Debug(("AMS: In update NP np name = %d np value = %d\n", npName, npVal));

	switch(npName){
	 case EVENT_CLASS_NP:
			if(eventClass_ ==  npVal){
				AMS_Debug(("AMS: event class Is does not changed \n"));
				return;
			}
			if (npVal == 0) npVal = DEFAULT_EVENT_CLASS;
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
		   if (npVal < 5) npVal = DEFAULT_LIVE_DURATION;
		   liveMinDuration_ = npVal;
		   break;
		// SKY NZ still doesn't have PVR solution
		/*case SPEED_MIN_DURATION_NP:
		   speedMinDuration_ = npVal;
		   break;*/

	   default:
		   break;
	}
    if (notification)
	   SendToObservers((unsigned short)notification);
}


/************************************************
*
************************************************/
void Config::printNP()
{
	AMS_Debug(("AMS: NP Params:\n" ));
	AMS_Debug(("sampleId_ = %d ", panelId_));
	AMS_Debug(("minDuration_ = %d ", liveMinDuration_));
	AMS_Debug(("playMinDuration_ = %d ", playMinDuration_));
	AMS_Debug(("speedMinDuration_ = %d ", speedMinDuration_));
	AMS_Debug(("eventClass_ = %d \n", eventClass_));
}

