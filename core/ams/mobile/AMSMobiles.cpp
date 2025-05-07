// AMSMobiles.cpp : Defines the entry point for the console application.
//

#include <stdafx.h>
#include <framework/inceventProcessor.h>
#include <framework/incoutBuffer.h>
#include <framework/incamsEvents.h>
#include <framework/incutils.h>
#include <config/incconfig.h>
#include <config/incconfigEP.h>
#include <live/inc/liveCompactor.h>
#include <live/inc/liveEP.h>
#include <signal/inc/signalCompactor.h>
#include <signal/inc/signalEP.h>
#include <ssfmngr/inc/ssfMngr.h>
#include <ssfmngr/inc/headersCompactor.h>
#include <ssfmngr/inc/ssfMngrEP.h>
#include "amsQueue.h"
#include "configParams.h"
#include "amsDebug.h"
#include "ams.h"
#include <fstream>
extern "C" {
	#include "np_tasks.h"
}

#define AMS_QUEUE_SIZE 255
#define AMS_STACK_SIZE 4096
#define AMS_ITEM_SIZE 25
#define TASK_PRIORITY 1

extern HWND WinHandle;
extern LPCWSTR ServerName;
extern LPCWSTR PageName;
extern int UniqueCardId;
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
SignalEP       signal;
ConfigEP       configEp;
SsfMngrEP      ssfEp;


LiveCompactor      liveComp   (&live);
SignalCompactor    signalComp (&signal);
HeaderCompactor    headerComp (&ssfEp);

void GetEvent(char* ev){
	np_Get_Message(_processHandle,(void*)ev,(NP_INT32) AMS_ITEM_SIZE, NULL);
}

void AMS_MAIN_EVENT(void*)
{
	EpList_[EP_LIVE]   = &live;
	EpList_[EP_SIGNAL] = &signal;
	EpList_[EP_CONFIG] = &configEp;
	EpList_[EP_SSFMNGR] = &ssfEp;

	char ev[AMS_ITEM_SIZE];
	while (1){
		
		GetEvent(ev);
		
		AmsEvent amsEv = (AmsEvent)ev[0];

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
AMSStatus AMS_Event(unsigned char source, short length,	unsigned char *ev)
{
	np_Send_Message(_processHandle,ev,length,NULL); 
	return AMS_SUCCESS;
}


bool static fileExists(int name){
	char* fileName=0;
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

void AMSInit(HWND WinHdl,LPCWSTR HTTPServer, LPCWSTR HTTPPage, int CardID)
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
	WinHandle = WinHdl;
	ServerName = HTTPServer;
	PageName = HTTPPage;
	UniqueCardId = CardID;	

	//look for existing files and forward them
	SsfAdapter* _ssf=SsfAdapter::GetInstance();
	for (int i=0;i<=MAXFILENAME;i++){
		if (fileExists(i)){
			_ssf->RequestImmediateForward(i,0);
		}
	}
			
	sprintf((char*)buf,"%c",INIT_SYSTEM);
	AMS_Event(MIDDLEWARE, strlen((char*)buf) , &buf[0]);
}

#ifdef AMS_SOCKET
#include <WinSock.h>
unsigned long __cdecl MyControllingFunction( LPVOID pParam )
{
	int	   n; // socket descriptor
	const int MAX_MSG = 128;
	char   msg[MAX_MSG];
	unsigned char ev[MAX_MSG];
	unsigned char source;
	short length;
	struct sockaddr_in sad; /* structure to hold server's address  */
	const int SERVERPORT = 1500;
	SOCKET IntSocket;         /* socket descriptors                  */
	WSADATA wsaData;

	WSAStartup(0x0101, &wsaData);
	memset((char *)&sad,0,sizeof(sad)); /* clear sockaddr structure */

	/* Create a socket */
	/*IntSocket = socket(PF_INET, SOCK_DGRAM, IPPROTO_UDP);*/
	IntSocket = socket(PF_INET, SOCK_DGRAM, 0);
	if (IntSocket < 0) {
		fprintf(stderr, "socket creation failed\n");
		exit(1);
	}

	/*u_long cmdPtr = 1;
	ioctlsocket(IntSocket, FIONBIO, &cmdPtr);*/

	sad.sin_family = AF_INET;         /* set family to Internet     */
	sad.sin_addr.s_addr = htonl(INADDR_ANY); /* set the local IP address   */
	sad.sin_port = htons((u_short)SERVERPORT);

	/* Bind a local address to the socket */
	if (bind(IntSocket, (struct sockaddr *)&sad, sizeof(sad)) < 0) {
		fprintf(stderr,"bind failed\n");
		exit(1);
	}

	while(1) {
		n = recv(IntSocket, msg, MAX_MSG, 0);
		if (n < 0) {
			AMS_Debug(("Cannot receive data!!\n"));
			/*Sleep(1000);*/
			continue;
		}
		AMS_Debug(("Message received: %s\n",msg));
		WinHandle = (HWND)SetLong(msg);
		source = msg[4];
		length = SetShort(&msg[5]);
		memcpy(ev,(void*)&msg[7],length);
		AMS_Event(source,length,ev);
	};
	return 0;
}


int AMSConnect()
{
	static int firstTime = true;
	if (firstTime)
	{
		HANDLE hThread = CreateThread( 0, 0, MyControllingFunction, 0, 0, 0);
		firstTime = false;
	}
	return 0;
}
#endif
