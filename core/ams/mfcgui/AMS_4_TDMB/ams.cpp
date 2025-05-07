// AMSMobiles.cpp : Defines the entry point for the console application.
//

#include "stdafx.h"

//#include <Framework/outBuffer.h>
#include <framework/inc/amsEvents.h>
#include <framework/inc/eventProcessor.h>
//#include <Framework/utils.h>
//#include <Config/config.h>
#include <config/inc/configEP.h>
#include <live/inc/liveCompactor.h>
#include <live/inc/liveEP.h>
//#include <Signal/signalCompactor.h>
//#include <Signal/signalEP.h>
//#include <SsfMngr/ssfMngr.h>
#include <ssfmngr/inc/headersCompactor.h>
#include <ssfmngr/inc/ssfMngrEP.h>
//#include "amsQueue.h"
//#include "configParams.h"
//#include "amsDebug.h"
#include <fstream>
extern "C" {
	#include "np_tasks.h"
	#include "ams.h"
}

#define AMS_QUEUE_SIZE 255
#define AMS_STACK_SIZE 4096
#define AMS_ITEM_SIZE 25
#define TASK_PRIORITY 1

//extern HWND WinHandle;
//extern LPCWSTR ServerName;
//extern LPCWSTR PageName;
extern long _UniqueId;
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
	{SIGNAL_LOSS,EP_SIGNAL},
	{SIGNAL_LOCK,EP_SIGNAL},
	{SIGNAL_TIMERTICK,EP_SIGNAL},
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
//SignalEP       signal;
ConfigEP       configEp;
SsfMngrEP      ssfEp;


LiveCompactor      liveComp   (&live);
//SignalCompactor    signalComp (&signal);
HeaderCompactor    headerComp (&ssfEp);

void GetEvent(void* ev){
	np_Get_Message(_processHandle,ev,(NP_INT32) AMS_ITEM_SIZE, NULL);
}

void AMS_MAIN_EVENT(void*)
{
	EpList_[EP_LIVE]   = &live;
//	EpList_[EP_SIGNAL] = &signal;
	EpList_[EP_CONFIG] = &configEp;
	EpList_[EP_SSFMNGR] = &ssfEp;

	char *ev;
	char block[AMS_ITEM_SIZE];
	ev=block;
	while (1){

		GetEvent(ev);

		AmsEvent amsEv = (AmsEvent)*ev;

		//hack for testing. 
		if (amsEv == NO_AMS_EVENT) {
			SsfMngr::GetInstance()->Close(true,0);
		}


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
		case (AMSDescTag_TDMBProg_open):
			length = sizeof(AMSDesc_TDMBProgramOpen);
			break;
		case (AMSDescTag_Standby):
			length = sizeof(AMSDesc_Stdby);
			break;
		default:
			length = AMS_ITEM_SIZE;
	}
	np_Send_Message(_processHandle,ev,length,NULL); 
	return AMS_SUCCESS;
}


bool static fileExists(int name){
	char fileName[MAXFILENAMESIZE];
	sprintf(fileName, "%ld", name); 
	std::ifstream f;
	f.open(fileName, std::ios_base::binary | std::ios_base::in);
	if (!f.good() || f.eof() || !f.is_open()) { return 0; }
	f.seekg(0, std::ios_base::beg);
	std::ifstream::pos_type begin_pos = f.tellg();
	f.seekg(0, std::ios_base::end);
	int fileSize= static_cast<int>(f.tellg() - begin_pos);
	return (fileSize>0);
}

//void AMSInit(HWND WinHdl,LPCWSTR HTTPServer, LPCWSTR HTTPPage, int CardID)
AMSStatus AMS_Init(unsigned short ID_length, void* Unique_ID)
{
	np_CreateProcess((NP_UINT8*) "main_loop", 
		AMS_MAIN_EVENT, 
		TASK_PRIORITY,
		AMS_STACK_SIZE,
		AMS_QUEUE_SIZE,
		AMS_ITEM_SIZE,
		&_processHandle,
		NULL);

	unsigned char buf[10];
	//WinHandle = WinHdl;
	//ServerName = HTTPServer;
	//PageName = HTTPPage;
	_UniqueId=*(long*)Unique_ID;
	

	//look for existing files and forward them
	/*SsfAdapter* _ssf=SsfAdapter::GetInstance();
	for (int i=0;i<=MAXFILENAME;i++){
		if (fileExists(i)){
			_ssf->RequestImmediateForward(i,0);
		}
	}*/

	sprintf((char*)buf,"%c",INIT_SYSTEM);
	AMS_Event(buf); //temp - must build struct fr this! TODO

	return AMS_SUCCESS;
}
