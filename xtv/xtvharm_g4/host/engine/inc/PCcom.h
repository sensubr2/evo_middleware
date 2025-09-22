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
*  File Name			: PCcom.h
*  Author				: Shlomo Waksman
*  Originated			: 30/07/01 
*						:
*  Description			: This header includes prototypes of static variables wrappers,
*						: and general definitions for the communication module.
*						:			
*						: The communication module was developed for the Harmonizer tool(RASP/XTVFS), but it is 
*						: a general module that gives the ability to comunicate the Target(IRD) and the
*						: Host (PC).
*						:
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision: 1 $$Author: Obental $$Date: 7/20/05 8:35p $
*
******************************************************************************/

/****************************************************************
*							VSS									*
*****************************************************************
*$Archive: /XTV/XTVHarmonizer/HarmG4/Host/engine/inc/PCcom.h $Author: SWaksman
*$Date: 7/20/05 8:35p $Modtime:
*$Revision: 1 $Workfile:
*$History: PCcom.h $ 	File history, VSS format
 * 
 * *****************  Version 1  *****************
 * User: Obental      Date: 7/20/05    Time: 8:35p
 * Created in $/XTV/XTVHarmonizer/HarmG4/Host/engine/inc
 * copy Host(GUI) files from ClearCase to SourceSafe
 * Version G4 4.0.6
 * Source: 
 * From Stream:       G4env_proj\G4env_proj_Integration
 * base line:             G4env_proj_07_20_2005_G4_406.4626
 * Selector: baseline:G4env_proj_07_20_2005_G4_406.4626@\SkyLA_PVOB
 * 
 * *****************  Version 5  *****************
 * User: Swaksman     Date: 11/15/01   Time: 11:02a
 * Updated in $/XTV/XTVHarmonizer/UserInterface/GUI/MFC/COMMUNICATION.DLL/INC
 * Set header to be VSS compliant.
*/
#ifndef __PCCOM_H__
#define __PCCOM_H__

#include <StdAfx.h>
#include "XtvTypes.h"

/*typedef unsigned char			UBYTE;*/
#define NDS_INFINITE			1 

/*Messages*/
#define NEW_MESSAGE				1000

/*Gral*/
/*  #define QUEUE_MSG_SIZE			0x10          11/11/2001 in communication.h */
#define TASK_PRIORITY			6
#define TASK_STACK_SIZE			50000

/*this sem. locks the h/w comunication*/


typedef unsigned long			NDS_HANDLE;
typedef int						XTVCOMSTATUS;

typedef struct _message_item{
	XULONG app_id;
	XULONG length;
	XULONG add1;
	XULONG add2;
	XULONG counter;
	XUCHAR data[MSG_LEN];
}message_item;

typedef enum
{
	XTVCOM_SUCCESS = 0,			/* success						*/
	XTVCOM_FAILURE			    /* general failure				*/
	/* Add more error return codes here, as needed.				*/
} XTVCOM_STATUS;

typedef unsigned long			INTERNAL_MSG;

/*trhreads heandles*/


#define LOCAL_FILE		0
#define DISTANT_FILE	1

#define CHUNK_SIZE		0x400// 1024 for file transferring through serial port.

/*internal communication.cpp methods*/
const char getGSynchronize();

void setGDataString(char *inputStr);

const HANDLE getEventHandle();

void setGEndOfCommand(int newgEndOfCommand);

FileManipulating *getGlobalFileManipulatingObj();

ScriptManipulating *getGlobalScriptManipulatingObj();

const char *getScriptPath();

void setConnectStatus(int connectStatus);

void setNowTransfering(int nowTransfering);

const IPAddress *getGIPaddress();

CLBK_FUNC *getGCallBackFunc();

Msg_CLBK_FUNC_type *getMsgCBFunc();

const void incClosedTasks();

const XACTION getPutGet();



/*internal DataTransferSocketThread.cpp methods*/
void setTransferFilePath(char *filePath,int LocalOrDistant);

const char *getTransferFilePath(int LocalOrDistant);



/*internal IRD2PC.cpp methods*/
void set_recv_task_delay(int newDelay);
#define NORMAL_RECV_TASK_DELAY		100


#endif /* __PCCOM_H__ */



