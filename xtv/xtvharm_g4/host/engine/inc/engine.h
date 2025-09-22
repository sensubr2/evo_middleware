/*****************************************************************************
*  Copyright (c) 2000  : NDS - News Digital Systems
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in News Digital Systems Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name			: XTV Harmonizer
*  Task/Module Name		:
*  File Name			: communication.h
*  Author				: Shlomo Waksman
*  Originated			: 30/07/01 
*						:
*  Description			: This file is the entry point for the DLL application.
*						: Responsible to init all the processes.
*						: Get a message from the VB com DLL and starts the delevering via the
*						: communication layer (com port).
*						:			
*						: The communication module was developed for the Harmonizer tool(RASP/XTVFS), but it is 
*						: a general module that gives the ability to comunicate the Target(IRD) and the
*						: Host (PC).
*						:
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision: 1 $$Author: Obental $$Date: 7/20/05 8:34p $
*
******************************************************************************/

#ifndef _ENGINE_H_INC
#define _ENGINE_H_INC

#ifdef __cplusplus
extern "C"
{
#endif
#include "XtvTypes.h"
#include "raspldi.h"
#include "xtvlite.h"
#include "XHDebug.h"
#ifdef __cplusplus
}
#endif

#include "RaspSimulatorMain.h"

#define QUEUE_MSG_SIZE			0x64U

#define MAX_FILES				0x6
#define MAX_FILENAME_SIZE		100
#define MAX_RASP_EVENTS_PIDS	10
#define TUNER_DATA_OFFSET		(MSG_LEN-24)


#define LOG_TOOL_MESSAGE 25


struct vb2vcDLL_message
{
	char str[MSG_LEN];
};

struct PidsAsBytes
{
	char Bytes[32*24];
};

typedef XUCHAR		KIND_OF_CHECKING;

typedef struct _CheckingInfo
{
	XUCHAR				PacketError;
	double				BitRate;
	XULONG				TickAv;
	KIND_OF_CHECKING	kindOfChecking;
	XULONG				TimerUnitsPerSecond;
	XUSHORT				MinTimeBetweenRaspTicks;
	XUSHORT				MaxTimeBetweenRaspTicks;
	XBOOL				JustTicks;
}SPECIFIC_CHECKING_INFO;

typedef enum _kindsOfChecking{
	COMPARE_EVENT=0,
	CHECK_TICK,
	BINARY_COMPARING,
	CHECK_TICKS_INTERVAL,
	CHECK_PAYLOADS
}CHECKING_STYLES;

#ifdef AsDll 
#define DllExport    __declspec( dllexport )
#else
#define DllExport    
#endif

//#ifdef CPPUser
class FileManipulating
{
public:
	virtual void AddFileOrDir(char *records,int sizeofrecords)=0;
	virtual void NumFileAndDir(char *summary)=0;
	virtual void RefreshHostExplorer(char *message)=0;
	virtual void RefreshTargetExplorer(char *message)=0;
	virtual void SetIRDFileSize(long filesize)=0;
	virtual void IncProgressBar()=0;
};

class ScriptManipulating
{
public:
	virtual void AddScriptRecord(char *record)=0;
};
//#endif

typedef enum connectionstate{						/* Actions. */
SOCK_DISCONNECT=0,
SOCK_FAIL,
SOCK_CONNECTED
} XCONNECTIONSTATE;

typedef enum actions{						/* Actions. */
	GET_FILE=0,								/* Get a file from the host to the client. */
	PUT_FILE,                               /* Put a file from the client to the host. */
	CLOSE_SOCKET
} XACTION;

typedef struct _ip_address{
	XUCHAR IP_1;
	XUCHAR IP_2;
	XUCHAR IP_3;
	XUCHAR IP_4;
} IPAddress;



#ifdef __cplusplus
extern "C"
{
#endif

typedef void CLBK_FUNC(unsigned long func_id,void *data,unsigned long length);

//This function creates the independents processes i.e. the receiver, the message parser,
//	the message sender and the respond process. 
typedef void __cdecl Msg_CLBK_FUNC_type(void *IRD_msg, int msg_type);

DllExport int __stdcall InitProcesses(char portnumber, Msg_CLBK_FUNC_type *MsgCBFunc);

DllExport void __stdcall SetCallBackFunction(CLBK_FUNC *callBackFunc);

DllExport int __stdcall ChangePort(char portnumber);

DllExport int __stdcall SetIPAddress(IPAddress IPs);

DllExport int __stdcall TransferFile_Through_Socket(char *localfile,char *distantfile,int put_get);

//Serial port file transferring support.(25.10.2001)
//DllExport int __stdcall TransferFile_Through_Serial(char *localfile,char *distantfile,int through_communication_layer,int put_get);

DllExport int __stdcall SendMessageToIRD(XULONG app_id,XULONG length,XULONG add1,XULONG add2,XUCHAR *data,char synchronize,XULONG timeOut=15000);

//This function enables sending communication messages from the user (GUI,script etc.) to the 
//the target over RS232 port (COM1/COM2).
DllExport int __stdcall VBSendMsg2IRD(XULONG app_id,XULONG length,XULONG add1,XULONG add2,vb2vcDLL_message &vb_vc_io,char synchronize);

DllExport int __stdcall SendRaspPIDs(PidsAsBytes &pid_bytes);

DllExport int __stdcall SendRaspMultipleTunerPIDs(MULTIPLE_RASP_INF *multipleRaspInf, XUSHORT simulationType);

#ifdef CPPUser
DllExport int __stdcall SendFileManipulatingObj(FileManipulating *obj);

DllExport int __stdcall CommitScript(char *ScriptPath,ScriptManipulating *obj);
#endif

DllExport int __stdcall CheckFiles(char *leftfilePath,char *rightfilePath,char *logfilePath,SPECIFIC_CHECKING_INFO sfi);

DllExport int __stdcall ExitAll();

DllExport int __stdcall SendMessageToCommunicationDLL(XULONG app_id,XULONG length,XULONG add1,XULONG add2,XUCHAR *data);

DllExport int __stdcall SetStreamData (XUCHAR *data, XL_STREAM_CONFIG *streamConfig, XULONG buffer_size);

DllExport int __stdcall StartSimulation(MULTIPLE_RASP_INF *simInfo);

DllExport int __stdcall SetDebugLevel(XHARM_DBG_COMP dwComp, XULONG dwLevel);

#ifdef __cplusplus
}


#endif


#endif
