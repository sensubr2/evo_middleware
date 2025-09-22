/******************************************************************************
*  Copyright (c) 2000  : NDS - News Digital Systems
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in News Digital Systems Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
*******************************************************************************
*
*  Project Name        : XTV Harmonizer
*  Task/Module Name    :
*  File Name           : Engine.cpp
*  Originated          : 30/07/01 
*
*  Description         : This file is the entry point for the DLL application.
*					   : Responsable to init all the processes.
*					   : Get a message from the VB com DLL and starts the delevering via the
*					   : communication layer (com port).
*					   :			
*					   : The communication module was developed for the Harmonizer tool(RASP/XTVFS), but it is 
*					   : a general module that gives the ability to comunicate the Target(IRD) and the
*					   : Host (PC).
*                      :
*******************************************************************************/


#include "stdafx.h"
#include <stdio.h>
#include "XtvTypes.h"
#include "TranslatorToHigh.h"
#include "compare.h"
#include "RaspSimulatorMain.h"
extern "C" {
#include "HarmUtil.h"
//#include "HarmVer.h"
#include "xhdebug.h"
}

/*****************************************************************************/

//processes main functions
NDS_OS_MAIN_FUNCTION			PCtoIRD_Task;
NDS_OS_MAIN_FUNCTION			MessageParserTask;
NDS_OS_MAIN_FUNCTION			StubSenderTask;
NDS_OS_MAIN_FUNCTION			StartCOM;
NDS_OS_MAIN_FUNCTION			SocketListenerClientTask;
NDS_OS_MAIN_FUNCTION			ScriptTask;
// NDS_OS_MAIN_FUNCTION			SerialFileTransferringTask;

//processes handlers.
NDS_HANDLE						DequeueParser_handle;
NDS_HANDLE						PCRespond_Handle;
NDS_HANDLE						StubSender_Handle;
NDS_HANDLE						ReceiveModule_handle;
NDS_HANDLE						SocketTask_handle;
NDS_HANDLE						ScriptTask_handle;
NDS_HANDLE						SerialFileTransferring_handle;



static char gSynchronize;//Determined by each message, says if sender is interesting in answer.
const char getGSynchronize(){return gSynchronize;}

static char gDataString[MSG_LEN]; //The answer in synchronize state seat in this array.
void setGDataString(char *inputStr){memcpy(gDataString,inputStr,MSG_LEN);}

static HANDLE eventhan;//The handle that waits for the answer from the IRD (via the fsmessageparser
const HANDLE getEventHandle(){return eventhan;}		//module.

static int gEndOfCommand;
void setGEndOfCommand(int newgEndOfCommand){gEndOfCommand=newgEndOfCommand;}

static FileManipulating *globalFileManipulatingObj;
FileManipulating *getGlobalFileManipulatingObj(){return globalFileManipulatingObj;}

static ScriptManipulating *globalScriptManipulatingObj;
ScriptManipulating *getGlobalScriptManipulatingObj(){return globalScriptManipulatingObj;}

static char scriptPath[100];
const char *getScriptPath(){return scriptPath;}

static int connect_status=SOCK_DISCONNECT;
void setConnectStatus(int connectStatus){connect_status=connectStatus;}

static int now_transfering;
void setNowTransfering(int nowTransfering){now_transfering=nowTransfering;}

static IPAddress gIPaddress;
const IPAddress *getGIPaddress(){return &gIPaddress;}

static closedTasks=0;
const void incClosedTasks(){closedTasks++;}

static XACTION PutGet;
const XACTION getPutGet(){return PutGet;}


static RASP_EVENT pids[32];

static CLBK_FUNC *gCallBackFunc=NULL;
CLBK_FUNC *getGCallBackFunc(){return gCallBackFunc;}

// Message CallBack function from the Harmonizer DLG to be run
// when some special messages will be received from the Target.
static Msg_CLBK_FUNC_type *gMsgCBFunc = NULL;
Msg_CLBK_FUNC_type *getMsgCBFunc() {return gMsgCBFunc;}

extern "C"
{

/*****************************************************************************/
int __stdcall InitProcesses(char portnumber, Msg_CLBK_FUNC_type *MsgCBFunc)
{
	LPCTSTR lpName;
	char eventname[10]="event";

	setExitFlag(0);

	/* only if portnumber > 0 initialize port. for IP this is done when 
	setting IP address*/
	if (portnumber > 0)
	{
	     setComPort((int)portnumber);
	     if(COM_init() != XTVCOM_SUCCESS)
		return 1;
	}

	lpName  =eventname;
	eventhan= CreateEvent(
		NULL,         // pointer to security attributes
		FALSE,		  // flag for manual-reset event
		FALSE,		  // flag for initial state
		lpName        // pointer to event-object name
	);
	
	gSynchronize=0;
	
	InitializeQueue();

	// Init the message ClBk function from the Harmonizer DLG.
	gMsgCBFunc = MsgCBFunc;

	if (NDS_OS_CreateProcess("receive",
							StartCOM,
							TASK_PRIORITY,
							TASK_STACK_SIZE,  
							QUEUE_MSG_SIZE,
							sizeof(INTERNAL_MSG),
							&ReceiveModule_handle) != NDS_OS_STATUS_OK){
			exit(1);
			return(XTVCOM_FAILURE);
			}

	if (NDS_OS_CreateProcess("Parser",
							MessageParserTask,
							TASK_PRIORITY,
							TASK_STACK_SIZE,  
							QUEUE_MSG_SIZE,
							sizeof(INTERNAL_MSG),
							&DequeueParser_handle) != NDS_OS_STATUS_OK){
		exit(1);
		return(XTVCOM_FAILURE);
	}

	if (NDS_OS_CreateProcess("Respond",
							PCtoIRD_Task,
							TASK_PRIORITY,
							TASK_STACK_SIZE,
							QUEUE_MSG_SIZE,
							sizeof(INTERNAL_MSG),
							&PCRespond_Handle) != NDS_OS_STATUS_OK){
		exit(1);
	}

	if (NDS_OS_CreateProcess("SocketManager",
							SocketListenerClientTask,
							TASK_PRIORITY,
							TASK_STACK_SIZE,  
							QUEUE_MSG_SIZE,
							sizeof(INTERNAL_MSG),
							&SocketTask_handle) != NDS_OS_STATUS_OK){
		exit(1);
		return(XTVCOM_FAILURE);
	}
	


  INIT_DBNLog_MESSAGES(DBNLOG_MAX_LEVEL);
  SEND_DBNLog_MsgARGS(10,1,"******************************************************");
  SEND_DBNLog_MsgARGS(10,1,"*                                                                     *");
  SEND_DBNLog_MsgARGS(10,1,"*                      XAppLow  (Host)               *");
  SEND_DBNLog_MsgARGS(10,1,"*                                                                     *");
  SEND_DBNLog_MsgARGS(10,1,"******************************************************");
  
  
  SEND_DBNLog_MsgARGS(10,1,"The com port has initialized!");
  SEND_DBNLog_MsgARGS(10,1,"Pls. Turn on the IRD.");

	return XTVCOM_SUCCESS;
}

/*****************************************************************************/
void __stdcall SetCallBackFunction(CLBK_FUNC *callBackFunc)
{
	gCallBackFunc=callBackFunc;
}

/*****************************************************************************/
int __stdcall ChangePort(char portnumber)
{
	setComPort((int)portnumber);

	return (PortChange());
}

/*****************************************************************************/
int __stdcall SetIPAddress(IPAddress IPs)
{
	char ipStr[20];
	gIPaddress.IP_1=IPs.IP_1;
	gIPaddress.IP_2=IPs.IP_2;
	gIPaddress.IP_3=IPs.IP_3;
	gIPaddress.IP_4=IPs.IP_4;
	
	sprintf(ipStr,"%d.%d.%d.%d",gIPaddress.IP_1,gIPaddress.IP_2,gIPaddress.IP_3,gIPaddress.IP_4);
	if (setTargetIPAddress(ipStr) != XTVCOM_SUCCESS)
		return 0;
	return 1;

/*	if(connect_status==SOCK_CONNECTED)
	{
		NDS_OS_Send_Message(SocketTask_handle,CLOSE_SOCKET);
		while(connect_status!=SOCK_DISCONNECT)
		{
			NDS_OS_Time_Delay (500);
		}
	}
	NDS_OS_Time_Delay (500);
	if (NDS_OS_CreateProcess("SocketManager",
							SocketListenerClientTask,
							TASK_PRIORITY,
							TASK_STACK_SIZE,  
							QUEUE_MSG_SIZE,
							sizeof(INTERNAL_MSG),
							&SocketTask_handle) != NDS_OS_STATUS_OK){
		return(XTVCOM_FAILURE);
	}
	while(connect_status==SOCK_DISCONNECT)
		{
			NDS_OS_Time_Delay (500);
		}
	if(connect_status==SOCK_FAIL)
	{
		connect_status=SOCK_DISCONNECT;
		return 0;
	}

	now_transfering=0;

	return 1; */
}

/*****************************************************************************/
int __stdcall TransferFile_Through_Socket(char *localfile,char *distantfile,int put_get)
{
	if(now_transfering)
	{
		return 0;
	}

	setTransferFilePath(localfile,LOCAL_FILE);
	setTransferFilePath(distantfile,DISTANT_FILE);
	
	NDS_OS_Send_Message(SocketTask_handle,put_get);
	
	return 1;
}

/*****************************************************************************/
// int __stdcall TransferFile_Through_Serial(char *localfile,char *distantfile,int through_communication_layer,int put_get)
// {
// 	const char *filePath;
// 	XUCHAR data[MSG_LEN];
// 
// 	setTransferFilePath(localfile,LOCAL_FILE);
// 	setTransferFilePath(distantfile,DISTANT_FILE);
// 	PutGet=(XACTION)put_get;
// 	switch(through_communication_layer)	{
// // 		case 0:
// 			ExitAll();
// 			if (NDS_OS_CreateProcess("SerialFileTransferring",
// 							SerialFileTransferringTask,
// 							TASK_PRIORITY,
// 							TASK_STACK_SIZE,  /*need to check*/
// 							QUEUE_MSG_SIZE,
// 							sizeof(INTERNAL_MSG),
// 							&SerialFileTransferring_handle) != NDS_OS_STATUS_OK)
// 			{
// 				return(X_ERROR);
// 			}
// 			break;
// 		case 1:
// 			filePath=getTransferFilePath(DISTANT_FILE);
// 			strcpy((char*)data,filePath);
// 			if(put_get==PUT_FILE)
// 				SendMsg2IRD(4,MSG_LEN,210,START_TRANSFERRING,data);
// 			else
// 				SendMsg2IRD(4,MSG_LEN,200,START_TRANSFERRING,data);
// 			return 0;
// 			break;
// 	}
// 
// 	return 0;
// }

	
/*****************************************************************************/
int __stdcall SendMessageToIRD(XULONG app_id,XULONG length,XULONG add1,XULONG add2,XUCHAR *data,char synchronize,XULONG timeOut)
{
	XTVCOMSTATUS                    status ;
	gSynchronize=synchronize;
	gEndOfCommand=0;
	DWORD	ret;
	status = SendMsg2IRD(app_id,
							length,
							add1,
							add2,
							data);

	while (gSynchronize && !gEndOfCommand)
	{
	    ret = WaitForSingleObject(eventhan,timeOut);
	    if((ret==WAIT_TIMEOUT) || (ret == WAIT_FAILED))
		    return 1; //fail
	    memcpy(data,gDataString,MSG_LEN);
	}
	return status;
}


/*****************************************************************************/
int __stdcall VBSendMsg2IRD(XULONG app_id,XULONG length,XULONG add1,XULONG add2,vb2vcDLL_message &vb_vc_io,char synchronize)
{
	int i;
	XUCHAR message_data[MSG_LEN];
	char *s=(char*)message_data;
	XTVCOMSTATUS                    status;

	gSynchronize=synchronize;
	gEndOfCommand=0;

	for(i=0;i<(int)length/*MSG_LEN*/;i++)
		s[i]=vb_vc_io.str[i];

	status = SendMsg2IRD(app_id,
							length,
							add1,
							add2,
							message_data);


	while (gSynchronize && !gEndOfCommand)
	{
		if(WaitForSingleObject(eventhan,30000)==WAIT_TIMEOUT)
			return 1; //fail
		for(i=0;i<MSG_LEN;i++)
			vb_vc_io.str[i]=gDataString[i];		
	}
	return status;
}

/*****************************************************************************/
int __stdcall SendRaspPIDs(PidsAsBytes &pid_bytes)
{
	void *pidPtr;
	void *bytesPtr;

	pidPtr=&pids[0].event_descriptor;
   	bytesPtr=&pid_bytes.Bytes[0];
    memcpy(pidPtr,bytesPtr,32*24);
	
    SEND_DBNLog_MsgARGS(10,3,"Preparing the ELU & the F2P at the Host.");

    SEND_DBNLog_MsgARGS(10,3,"XTVHARM - Waiting for events from the Target.");

	return (pids[2].event_descriptor+10);
}


/****************************************************************************
int __stdcall SendRaspMultipleTunerPIDs(MULTIPLE_RASP_INF *multipleRaspInf, XUSHORT simulationType)
{
	int i=0;
	char c_index[2];

	sprintf(c_index,"%d",multipleRaspInf->tunerNumber);
	strcpy((char*)multipleRaspInf->F2PFilePath,(char*)multipleRaspInf->GeneratedFilesPath);
	strcat((char*)multipleRaspInf->F2PFilePath,(char*)".f2p");
	strcat((char*)multipleRaspInf->F2PFilePath,(char*)c_index);
	strcpy((char*)multipleRaspInf->EventsFilePath,(char*)multipleRaspInf->GeneratedFilesPath);
	strcat((char*)multipleRaspInf->EventsFilePath,(char*)".events");
	strcat((char*)multipleRaspInf->EventsFilePath,(char*)c_index);
	strcpy((char*)multipleRaspInf->PayloadsFilePath,(char*)multipleRaspInf->GeneratedFilesPath);
	strcat((char*)multipleRaspInf->PayloadsFilePath,(char*)".payloads");
	strcat((char*)multipleRaspInf->PayloadsFilePath,(char*)c_index);

	strcpy((char*)multipleRaspInf->ECMPayloadsFilePath,(char*)multipleRaspInf->GeneratedFilesPath);
	strcat((char*)multipleRaspInf->ECMPayloadsFilePath,(char*)".ECMpayloads");
	strcat((char*)multipleRaspInf->ECMPayloadsFilePath,(char*)c_index);

	XTVTR_RunRaspHighMultiple(multipleRaspInf, simulationType);

	return (0);
}
*/
/*****************************************************************************/
int __stdcall SendFileManipulatingObj(FileManipulating *obj)
{
	globalFileManipulatingObj=obj;
	return 0;
}

/*****************************************************************************/
int __stdcall CommitScript(char *ScriptPath,ScriptManipulating *obj)
{
	globalScriptManipulatingObj=obj;
	strcpy(scriptPath,ScriptPath);
	if (NDS_OS_CreateProcess("ScriptManager",
							ScriptTask,
							TASK_PRIORITY,
							TASK_STACK_SIZE,  /*need to check*/
							QUEUE_MSG_SIZE,
							sizeof(INTERNAL_MSG),
							&ScriptTask_handle) != NDS_OS_STATUS_OK){
		return(XTVCOM_FAILURE);
	}
	return 0;
}

/*****************************************************************************/
int __stdcall CheckFiles(char *leftfilePath,char *rightfilePath,char *logfilePath,SPECIFIC_CHECKING_INFO sfi)
{
	switch(sfi.kindOfChecking)
	{
	case COMPARE_EVENT:
		return (CompEvent(leftfilePath,rightfilePath,logfilePath,NULL));
		break;
	case CHECK_TICK:
		return (CheckTick(leftfilePath,logfilePath,sfi.PacketError,sfi.BitRate,NULL,sfi.TickAv));
		break;
	case BINARY_COMPARING:
		return (BinaryComparing(leftfilePath,rightfilePath,logfilePath));
		break;
	case CHECK_TICKS_INTERVAL:
		return (COMPARE_CheckTicksInterval(leftfilePath,logfilePath,sfi.TimerUnitsPerSecond,sfi.MinTimeBetweenRaspTicks,sfi.MaxTimeBetweenRaspTicks,sfi.JustTicks));
		break;
	case CHECK_PAYLOADS:
		return (PLUVerification(leftfilePath, rightfilePath, logfilePath));
		break;
	}
	return 1;
}

/*****************************************************************************/
int __stdcall ExitAll()
{
	int i=0;

	setExitFlag(1);

	NDS_OS_Send_Message (DequeueParser_handle, 0);
	NDS_OS_Send_Message (PCRespond_Handle,0);
	NDS_OS_Send_Message(SocketTask_handle,CLOSE_SOCKET);
	
	CloseHandle(eventhan);
	
	while((closedTasks < 3) && (i++ < 100))
		NDS_OS_Time_Delay (100);

	if(i==100)
		return 1;//timeout
	return 0;
}

int __stdcall SetStreamData (XUCHAR *data, XL_STREAM_CONFIG *streamConfig, XULONG buffer_size)
{
	return UtilSetStreamData(data, streamConfig, buffer_size);
}


DllExport int __stdcall StartSimulation(MULTIPLE_RASP_INF *simInfo)
{
	return 0; //RASPSIMULATORMAIN_StartPCSimulation(simInfo);
}

DllExport int __stdcall SetDebugLevel(XHARM_DBG_COMP dwComp, XULONG dwLevel)
{
	return SendMsg2IRD(HARM_MSG_DEBUG_SETTING,
							0,
							(XULONG) dwComp,
							(XULONG) dwLevel,
							NULL);
}


} // extern "C"	
