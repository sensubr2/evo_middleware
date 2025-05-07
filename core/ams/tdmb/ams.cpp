// AMSMobiles.cpp : Defines the entry point for the console application.
//

#include "stdafx.h"

#include "ams.h"
#include <dvernpnc.h>
#include "np_tasks.h"
#include <framework/inc/amsEvents.h>
#include <framework/inc/eventProcessor.h>
//#include <Config/config.h>
#include <config/inc/configEP.h>
#include <live/inc/liveCompactor.h>
#include <live/inc/liveEP.h>
#include <ssfmngr/inc/headersCompactor.h>
#include <ssfmngr/inc/ssfMngrEP.h>
#include <ssfmngr/inc/VerifierAdapter.h>
//#include "amsQueue.h"
//#include "configParams.h"
//#include "amsDebug.h"

#define AMS_QUEUE_SIZE 255
#define AMS_STACK_SIZE 4096
#define AMS_ITEM_SIZE 25
#define TASK_PRIORITY 1

NP_UINT32 _processHandle;

/***********************************************************
*
***********************************************************/
static EventIdMap eventMap_[] = {
	{PROGRAM_OPEN,EP_LIVE},
	{PROGRAM_OFF,EP_LIVE},
	{LIVE_TIMERTICK,EP_LIVE},
	{STANDBY_IN,EP_LIVE},
	{STANDBY_OUT,EP_LIVE},
	{CALLBACK_TIMER,EP_SSFMNGR},
	{FS_UPDATE,EP_SSFMNGR},
	{INIT_SYSTEM,EP_SSFMNGR},
	{RESTART_TIMER,EP_SSFMNGR},
	{IMMEDIATE_CALLBACK, EP_SSFMNGR},
	{INIT_CONFIGURATION,EP_CONFIG},
	{NP_PARAM,EP_CONFIG},
	{LAST_EVENT,EP_LAST}
};

static EventProcessor *EpList_[EP_LAST];


LiveEP         live;
ConfigEP       configEp;
SsfMngrEP      ssfEp;

LiveCompactor      liveComp   (&live);
HeaderCompactor    headerComp (&ssfEp);

void GetEvent(void* ev){
	np_Get_Message(_processHandle,ev,(NP_INT32) AMS_ITEM_SIZE, NULL);
}

void AMS_MAIN_EVENT(void*)
{
	EpList_[EP_LIVE]   = &live;
	EpList_[EP_CONFIG] = &configEp;
	EpList_[EP_SSFMNGR] = &ssfEp;

	char *ev;
	char block[AMS_ITEM_SIZE];
	ev=block;
	while (1){

		GetEvent(ev);

		AmsEvent amsEv = (AmsEvent)*ev;

		//hack for testing. 
		/*if (amsEv == NO_AMS_EVENT) {
			SsfMngr::GetInstance()->Close(true,0);
		}*/


		for(int i=0; i< LAST_EVENT ; i++) {
			if(eventMap_[i].eventId_ == LAST_EVENT)
				break;
			else if( amsEv == eventMap_[i].eventId_){
				EpList_[eventMap_[i].ep_]->ProcessEvent((char*)ev);
				break;
			}
		}
	}
}


/***********************************************************
*out side function to add event to queue
***********************************************************/
AMSStatus AMS_Event(void *ev)
{
	unsigned int length;
	switch(((unsigned char*)ev)[0]){
		case AMSDescTag_TDMBProg_open:
		case AMSDescTag_TDMBProg_off:
			length = sizeof(AMSDesc_TDMBProgramOpen);
			break;
		default:
			length = AMS_ITEM_SIZE;
	}
	np_Send_Message(_processHandle,ev,length,NULL); 
	return AMS_SUCCESS;
}


AMSStatus AMS_Init(unsigned long Unique_ID)
{
	//Create a new process using Porting layer
	np_CreateProcess((NP_UINT8*) "main_loop", 
		AMS_MAIN_EVENT, 
		TASK_PRIORITY,
		AMS_STACK_SIZE,
		AMS_QUEUE_SIZE,
		AMS_ITEM_SIZE,
		&_processHandle,
		NULL);

	//Set card ID
	VerifierAdapter::GetInstance()->SetCardId(Unique_ID);

	//TDMB: Init the system
	unsigned char buf[] = {INIT_SYSTEM};
	AMS_Event(buf);

	return AMS_SUCCESS;
}

AMSStatus AMS_Close()
{
	//Report Standby IN (closing application)
	unsigned char buf[] = {STANDBY_IN};
	AMS_Event((void*)buf);

	return AMS_SUCCESS;
}
