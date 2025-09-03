/***************************************************************************
 *     Copyright (c) 2005-2009, Broadcom Corporation
 *     All Rights Reserved
 *     Confidential Property of Broadcom Corporation
 *
 *  THIS SOFTWARE MAY ONLY BE USED SUBJECT TO AN EXECUTED SOFTWARE LICENSE
 *  AGREEMENT  BETWEEN THE USER AND BROADCOM.  YOU HAVE NO RIGHT TO USE OR
 *  EXPLOIT THIS MATERIAL EXCEPT SUBJECT TO THE TERMS OF SUCH AN AGREEMENT.
 *
 * $brcm_Workfile: XRPC.c $
 * $brcm_Revision: M3_NDS_HDI4/4 $
 * $brcm_Date: 6/16/09 8:14a $
 *
 * Module Description: This file was obtained from NDS.
 * 
 *  Copyright (c) 2002  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  XTV
 *  Task/Module Name    :
 *  File Name           :
 *  Author              : Dany K., Jan 2002
 *  Originated          :
 *
 *  Description         : XRPC implementation for XRPC server and client
 *
 *
 * 
 * Revision History:
 *
 * $brcm_Log: /HDI/Hdi_4/test/simple_av/svptest/server/XRPC.c $
 * 
 * M3_NDS_HDI4/4   6/16/09 8:14a agadre
 * CSP237016: Update server components to match version M.
 * 
 * M3_NDS_HDI4/3   5/8/09 9:28a agadre
 * CSP228725: Use the task priority manager to figure out the task
 * priority to use.
 * 
 * M3_NDS_HDI4/2   4/16/09 2:08p agadre
 * CSP224255: Add bkni_multi.h
 * 
 * M3_NDS_HDI4/1   2/10/09 12:15p agadre
 * CSP208604: Add SVP Harmonizer within our build system.
 * 
 * yonglu_97454_NDS_HDI4/5   12/17/07 2:17p yonglu
 * CSP142245:
 * 
 * yonglu_97454_NDS_HDI4/4   12/11/07 5:35p yonglu
 * CSP142245: modified the call remote function logic. Previous it was
 * called in isr context. Now it's run in a task context
 *
 *
 ***************************************************************************/

/**********************************************************/
/*        INCLUDE FILES        */
/**********************************************************/

/* system include files */
#include <stdio.h>
#include <string.h>
#include <stdarg.h>

/* application include files */
#include "type.h"
#include "hditype.h"
#include "hdievent.h"
#include "bstd.h"
#include "bkni.h"
#include "bcmtaskpriority.h"
#include "xporting.h"
/* #include "Xgeneral.h" */
#define XLOG_DEFAULT_MSG_PREFIX "XRPC" /* for logged msgs prefix */
#include "Xlog.h"

#include "XtvTypes.h"
#include "XRemoteMsg.h"
#include "XRPC.h"

#include "bkni_multi.h"

/**********************************************************/
/*        GLOBAL DEFINITIONS AND VARIABLES        */
/**********************************************************/

static const char *VersionString = "@(#)XRPC: version 1.00a "__DATE__" " __TIME__; /* version string for WHAT.COM */

/**********************************************************/
/* registered XRPC interfaces (function tables) */

#define	XRPC_MAX_INTERFACES		64 /* max supported XRPC interfaces */

typedef struct _XRPC_INTERFACE
{
	int		m_ifID;	/* interface ID */
	int		m_numFunctions; /* number of functions in function table, -1 if interface is not registered */
	XRPC_FUNC_TYPE **m_funcTable; /* function table */
} XRPC_INTERFACE;


static XRPC_INTERFACE		XRPC_Interface[XRPC_MAX_INTERFACES];

#define XRPC_IF_ID_RESERVED		(0) /* this interface id is reserved for XRPC internal control calls */
#define XRPC_FUNC_ID_EVENT		(0) /* this is always the event handling function id - the first function pointer in the table */

static int  remoteCallHandle;
static int  *remoteReplyArgListLen; 
static char *remoteReplyArgList;

/**********************************************************/
/* remote procedure call buffer struct */

/* use XTV types to get constant width on different platforms */
/* optimization - since MEANWHILE we are using RS232 communication we try to save bytes in the message header */
typedef struct _XRPC_REMOTE_FUNC_CALL
{
	/*XLONG*/XUCHAR		m_callerID;		/* call initiator ID */
	/*XLONG*/XUCHAR		m_serverID;		/* call destination ID or ANY */
	/*XLONG*/XUCHAR		m_ifID;		/* called function interface id */
	/*XLONG*/ XUCHAR		m_funcID;		/* called function id */
	/**XLONG**/XUSHORT	m_callHandle;	/* unique call handle (from this caller) - to identify the call reply */
	/*XLONG*XUSHORT*/XUSHORT	m_flags;		/* call flags - defined below */
	XRPC_STATUS		m_replyStatus;	/* call status reply from server, XRPC_STATUS values */
	/**XLONG**/XUSHORT		m_argListLen;	/* function argument list len */
	XCHAR		*m_argList; /* pointer to function argument list */
} XRPC_REMOTE_FUNC_CALL;

/* XRPC remote procedure call flags */
#define XRPC_FLAGS_CALL_REPLY		0x01 /* this message is a call reply */
#define XRPC_FLAGS_ASYNC_CALL		0x02 /* asynchronous call - do not wait for reply */
#define XRPC_FLAGS_CONTROL_CALL		0x04 /* this is an XRPC control call */


/* max allowed size of sent/received call info buffer */
#define XRPC_MAX_CALL_BUF_SIZE	(XRPC_MAX_ARG_LIST_SIZE + sizeof(XRPC_REMOTE_FUNC_CALL))


/**********************************************************/
/* remote calls settings */

static int		MyCallerID = XRPC_SERVER_ID_ANY; /* my current caller id for remote calls */
static int		DestServerID = XRPC_SERVER_ID_ANY; /* current call destination server ID */
static int		RemoteCallTimeout = 0xffffffff; /* remote calls timeout, millisecs */
static int		NextRemoteCallHandle = 1; /* unique handle to ID each remote calll */

static void		*SendRequestSem; /* semaphor to serialize sending remote requests */

/*#define SERIALIZE_REMOTE_CALLS / * define this to serialize remote calls */


/**********************************************************/
/* wait for remote reply parameters */

XRPC_REMOTE_FUNC_CALL * LastReply; /* last received remote reply to my call */

static int		TasksWaitingForReply = 0; /* number of tasks waiting for reply on a remote request */
static int		TasksToActivate = 0; /* number of waiting tasks that still need to be activated to check the last reply - to make sure all of them did it */

static void		*CheckReplySem; /* semaphore to signal to waiting tasks that a new reply or timeout arrived  */
static void		*CheckNextReplySem; /* semaphore to signal to waiting tasks that checked the reply that they can wait for the next reply */
static void		*AllTasksActivatedSem; /* semaphore to signal that all waiting tasks were activated */

#define WAIT_TIMER_RESOLUTION_MS      200000 /* 500*/ /* waiting tasks timeout timer resolution, millisecs */

/**********************************************************/
/* communication listener task properties */

static XRPC_REMOTE_FUNC_CALL LastReceivedCall; /* last received remote message details - either call or reply */

X_NDS_OS_MAIN_FUNCTION		CommListenTask;
X_NDS_OS_MAIN_FUNCTION		RemoteEventTask;
static /*NDS_HANDLE*/ unsigned long		CommListenTaskHandle;
static /*NDS_HANDLE*/ unsigned long		RemoteEventTaskHandle;
static int		CommListenTaskStopFlag = 0;
static int		RemoteEventTaskStopFlag = 0;

#define TASK_PRIORITY		    NDS_OS_PRIORITY_04
#define TASK_STACK_SIZE         8*1024
#define TASK_MSG_QUEUE_SIZE		16
typedef unsigned long			TASK_MSG;


/**********************************************************/
/* timer task properties */

X_NDS_OS_MAIN_FUNCTION		TimerTask;
/*NDS_HANDLE*/ unsigned long		TimerTaskHandle;
static int		TimerTaskStopFlag = 0;

/* this event is sent from ISR to call remote function */
static	BKNI_EventHandle hCallRemoteEvent;	
/**********************************************************/
/*        FUNCTION DECLARATIONS        */
/**********************************************************/

static int FindInterfaceID(int interfaceID);

static int	PackCallBuf(XRPC_REMOTE_FUNC_CALL * call, int * callBufLen, char * callBuf);
static int	UnpackCallBuf(int callBufLen, char * callBuf, XRPC_REMOTE_FUNC_CALL * call);

static XRPC_STATUS CallRemoteFunction(int interfaceID, int funcID, int argListLen, char * argList, int callFlags, int * replyArgListLen, char * replyArgList);
static XRPC_STATUS WaitForCallReply(int callHandle, int timeout, int * replyArgListLen, char * replyArgList);
static XRPC_STATUS WaitToggleSem(void * sem);
static XRPC_STATUS ActivateAllWaitingTasksOnce(XRPC_REMOTE_FUNC_CALL * call);
static XRPC_STATUS HandleFunctionReply(XRPC_REMOTE_FUNC_CALL * call);

static XRPC_STATUS DoFunctionCall(XRPC_REMOTE_FUNC_CALL * call);
static XRPC_STATUS SendRemoteCallMsg(XRPC_REMOTE_FUNC_CALL * call);
void Xlog_Print( const char *format, ...);

/**********************************************************/
/*        FUNCTIONS        */
/**********************************************************/

/**********************************************************/
XRPC_STATUS XRPC_Init(void)
{
	int i;
	BERR_Code rc;

    XLOG_MSG(VersionString);
	XLOG_MSG("XRPC_Init:\r\n");

	MyCallerID = XRPC_SERVER_ID_ANY;
	DestServerID = XRPC_SERVER_ID_ANY;
	NextRemoteCallHandle = 1;

	/* init registered interfaces list */
	for (i = 0; i < XRPC_MAX_INTERFACES; i++)
		XRPC_Interface[i].m_numFunctions = -1; /* mark as not registered */

	/* NOTE: assume XRemoteMsg is already initialized */

	/* create send requests semaphore */
    if (XLOG_ERR( X_NDS_OS_CreateSemaphore(& SendRequestSem, 0) != X_NDS_OS_STATUS_OK ))
		return XRPC_STATUS_ERROR;

	/* create comm listen semaphores */
    if (XLOG_ERR( X_NDS_OS_CreateSemaphore(& CheckReplySem, 0) != X_NDS_OS_STATUS_OK ))
		return XRPC_STATUS_ERROR;

    if (XLOG_ERR( X_NDS_OS_CreateSemaphore(& CheckNextReplySem, 0) != X_NDS_OS_STATUS_OK ))
		return XRPC_STATUS_ERROR;

    if (XLOG_ERR( X_NDS_OS_CreateSemaphore(& AllTasksActivatedSem, 0) != X_NDS_OS_STATUS_OK ))
		return XRPC_STATUS_ERROR;

	TasksWaitingForReply = 0;

	/* create comm listener task */
	CommListenTaskStopFlag = 0;
    if (XLOG_ERR( X_NDS_OS_CreateProcess("XRPCCommListenTask", CommListenTask,
            eTaskPriorityBand_Normal, TASK_STACK_SIZE, TASK_MSG_QUEUE_SIZE, sizeof(TASK_MSG),
			& CommListenTaskHandle) != X_NDS_OS_STATUS_OK ))
		return XRPC_STATUS_ERROR;

	/* create timer task */
	TimerTaskStopFlag = 0;
    if (XLOG_ERR( X_NDS_OS_CreateProcess("XRPCTimer", TimerTask,
            eTaskPriorityBand_Normal, TASK_STACK_SIZE, TASK_MSG_QUEUE_SIZE, sizeof(TASK_MSG),
			& TimerTaskHandle) != X_NDS_OS_STATUS_OK ))
		return XRPC_STATUS_ERROR;

	/* release semaphores to start work */
    if (XLOG_ERR( X_NDS_OS_ReleaseSemaphore(SendRequestSem) != X_NDS_OS_STATUS_OK ))
		return XRPC_STATUS_ERROR;

	rc = BKNI_CreateEvent(&(hCallRemoteEvent));
	if (rc != BERR_SUCCESS) {
		BKNI_Printf("Failed to create event\n");
		return XRPC_STATUS_ERROR;
	}

	RemoteEventTaskStopFlag = 0;
    if (XLOG_ERR( X_NDS_OS_CreateProcess("XRPCRemoteEventTask", RemoteEventTask,
            eTaskPriorityBand_Normal, TASK_STACK_SIZE, TASK_MSG_QUEUE_SIZE, sizeof(TASK_MSG),
			& RemoteEventTaskHandle) != X_NDS_OS_STATUS_OK ))
		return XRPC_STATUS_ERROR;

    XLOG_MSG(("XRPC initialized\n\r"));

	return XRPC_STATUS_OK;
}


/**********************************************************/
XRPC_STATUS XRPC_Shut(void)
{
	XLOG_MSG("XRPC_Shut:\r\n");


	/* stop communication listener task */
	CommListenTaskStopFlag = 1;

	/* stop remote event task */
	RemoteEventTaskStopFlag = 1;

	/* shut remote messages communication */
	XLOG_ERR( XRemoteMsg_Shut() != XRMSG_STATUS_OK );

	/* delete semaphores is not supported in NDS_OS porting */

	/* do we need to wait for tasks to finish before exiting ? how ? */

	return XRPC_STATUS_OK;
}


/**********************************************************/
XRPC_STATUS XRPC_SetCallerID(int callerID)
{
	XLOG_MSG("XRPC_SetCallerID: callerID= %d\n\r", callerID);

	MyCallerID = callerID;
	return XRPC_STATUS_OK;
}


/**********************************************************/
XRPC_STATUS XRPC_GetCallerID(int * callerID)
{
	*callerID = MyCallerID;
	return XRPC_STATUS_OK;
}


/**********************************************************/
XRPC_STATUS XRPC_SetServerID(int serverID)
{
	XLOG_MSG("XRPC_SetServerID: serverID= %d\n\r", serverID);

	DestServerID = serverID;
	return XRPC_STATUS_OK;
}


/**********************************************************/
XRPC_STATUS XRPC_GetServerID(int * serverID)
{
	*serverID = DestServerID;
	return XRPC_STATUS_OK;
}


/**********************************************************/
XRPC_STATUS XRPC_SetCallTimeout(int timeout)
{
	XLOG_MSG("XRPC_SetCallTimeout: timeout= %d\n\r", timeout);

	RemoteCallTimeout = timeout;
	return XRPC_STATUS_OK;
}


/**********************************************************/
XRPC_STATUS XRPC_GetCallTimeout(int * timeout)
{
	*timeout = RemoteCallTimeout;
	return XRPC_STATUS_OK;
}


/**********************************************************/
XRPC_STATUS XRPC_RegisterInterfaceFunctions(int interfaceID, int numFunctions, XRPC_FUNC_TYPE *funcTable[])
{
	int i, found = -1, free = -1;

	XLOG_MSG("XRPC_RegisterInterfaceFunctions: registering interface ID= %d, numFunctions= %d\n\r", interfaceID, numFunctions);

	/* PROBLEM - these functions should prevent receiving XRPC calls and calling DoFunctionCall
	while registering new interface - do we need an extra semaphore for this ? */

	if (XLOG_ERR( interfaceID <= 0 ))
		return XRPC_STATUS_BAD_PARAM;
	if (XLOG_ERR( numFunctions < 0 ))
		return XRPC_STATUS_BAD_PARAM;

	/* to make this function thread-safe and prevent simultaneous calling from 2 threads (optimization - use the existing semaphore) */
    if (XLOG_ERR( X_NDS_OS_RequestSemaphore(SendRequestSem) != X_NDS_OS_STATUS_OK ))
		return XRPC_STATUS_ERROR;

	/* check if this interface is already registered, and search for free slot */
	for (i = 0; i < XRPC_MAX_INTERFACES; i++)
	{
		if (XRPC_Interface[i].m_numFunctions < 0)
		{
			if (free < 0) free = i;
			continue;
		}
		if (XRPC_Interface[i].m_ifID == interfaceID)
		{
			found = i;
			break;
		}
	}

	if (XLOG_ERR( found >= 0 )) /* id found */
	{
        XLOG_ERR( X_NDS_OS_ReleaseSemaphore(SendRequestSem) != X_NDS_OS_STATUS_OK );
		return XRPC_STATUS_IF_EXISTS;
	}
	if (XLOG_ERR( free < 0 )) /* no free space */
	{
        XLOG_ERR( X_NDS_OS_ReleaseSemaphore(SendRequestSem) != X_NDS_OS_STATUS_OK );
		return XRPC_TOO_MANY_IF;
	}

	/* add new interface to the list */
	XRPC_Interface[free].m_ifID = interfaceID;
	XRPC_Interface[free].m_funcTable = funcTable;
	XRPC_Interface[free].m_numFunctions = numFunctions; /* this comes last because FindInterfaceID() in DoFunctionCall its not protected by semaphore */

    if (XLOG_ERR( X_NDS_OS_ReleaseSemaphore(SendRequestSem) != X_NDS_OS_STATUS_OK ))
		return XRPC_STATUS_ERROR;

	return XRPC_STATUS_OK;
}


/**********************************************************/
XRPC_STATUS XRPC_UnregisterInterfaceFunctions(int interfaceID)
{
	int found;

	XLOG_MSG("XRPC_UnregisterInterfaceFunctions: unregistering interface ID= %d\n\r", interfaceID);

	if (XLOG_ERR( interfaceID <= 0 ))
		return XRPC_STATUS_BAD_PARAM;

	/* to make this function thread-safe and prevent simultaneous calling from 2 threads (optimization - use the existing semaphore) */
    if (XLOG_ERR( X_NDS_OS_RequestSemaphore(SendRequestSem) != X_NDS_OS_STATUS_OK ))
		return XRPC_STATUS_ERROR;

	found = FindInterfaceID(interfaceID);

	if (XLOG_ERR( found < 0 )) /* id not found */
	{
        XLOG_ERR( X_NDS_OS_ReleaseSemaphore(SendRequestSem) != X_NDS_OS_STATUS_OK );
		return XRPC_STATUS_IF_UNDEFINED;
	}

	/* mark this space as free */
	XRPC_Interface[found].m_numFunctions = -1;

    if (XLOG_ERR( X_NDS_OS_ReleaseSemaphore(SendRequestSem) != X_NDS_OS_STATUS_OK ))
		return XRPC_STATUS_ERROR;

	return XRPC_STATUS_OK;
}


/**********************************************************/
XRPC_STATUS XRPC_SetEventNotifyFunction(int interfaceID, XRPC_FUNC_TYPE * func)
{
	int found;

	XLOG_MSG("XRPC_SetEventNotifyFunction: interface ID= %d, func= 0x%x\n\r", interfaceID, func);

	if (XLOG_ERR( interfaceID <= 0 ))
		return XRPC_STATUS_BAD_PARAM;

	/* to make this function thread-safe and prevent simultaneous calling from 2 threads (optimization - use the existing semaphore) */
    if (XLOG_ERR( X_NDS_OS_RequestSemaphore(SendRequestSem) != X_NDS_OS_STATUS_OK ))
		return XRPC_STATUS_ERROR;

	found = FindInterfaceID(interfaceID);

	if (XLOG_ERR( found < 0 )) /* id not found */
	{
        XLOG_ERR( X_NDS_OS_ReleaseSemaphore(SendRequestSem) != X_NDS_OS_STATUS_OK );
		return XRPC_STATUS_IF_UNDEFINED;
	}

	/* set the funtion pointer */
	XRPC_Interface[found].m_funcTable[XRPC_FUNC_ID_EVENT] = func;

    if (XLOG_ERR( X_NDS_OS_ReleaseSemaphore(SendRequestSem) != X_NDS_OS_STATUS_OK ))
		return XRPC_STATUS_ERROR;

	return XRPC_STATUS_OK;
}


/**********************************************************/
XRPC_STATUS XRPC_UnsetEventNotifyFunction(int interfaceID)
{
	return XRPC_SetEventNotifyFunction(interfaceID, NULL);
}

/**********************************************************/
XRPC_STATUS XRPC_CallRemoteFunction(int interfaceID, int funcID, int argListLen, char *argList,  int *replyArgListLen, char *replyArgList)
{
	XRPC_STATUS stat;
	XLOG_MSG("XRPC_CallRemoteFunction: calling remote func - interfaceID= %d, funcID= %d, argListLen= %d\n\r",
		interfaceID, funcID, argListLen);

	stat = CallRemoteFunction(interfaceID, funcID, argListLen, argList, 0,  replyArgListLen, replyArgList);
	XLOG_MSG("CallRemoteFunction returned %d\n\r",stat);

	return XRPC_STATUS_OK;
}


/**********************************************************/
XRPC_STATUS XRPC_SendRemoteEvent(int interfaceID, int eventDataLen, char *eventData)
{
	int replyArgListLen; /* call the event function with this pointer and not NULL, in case it decides to set it to 0 */
	XRPC_STATUS stat;

	XLOG_MSG("XRPC_SendRemoteEvent: interfaceID= %d, eventDataLen= %d\n\r", interfaceID, eventDataLen);

	/* events are asynchronous calls which do not return any data */
	stat = CallRemoteFunction(interfaceID, XRPC_FUNC_ID_EVENT, eventDataLen, eventData, XRPC_FLAGS_ASYNC_CALL, & replyArgListLen, NULL);
	XLOG_MSG("CallRemoteFunction returned %d\n\r",stat);
	return stat;
}


/**********************************************************/
int XRPC_RemotePrintf(char * format, ...)
{
	va_list args;
	static char msg[XRPC_MAX_ARG_LIST_SIZE];
	int numChars;
	va_start(args, format);

	numChars = vsprintf(msg, format, args);
	va_end(args);
	if (numChars <= 0)
		return numChars;
	if (numChars >= XRPC_MAX_ARG_LIST_SIZE) /* we have a memory overrun - maybe all will crash */
		return -1;

	/* send the message to the server */
	if (XLOG_ERR( CallRemoteFunction(XRPC_IF_ID_RESERVED, XRPC_FUNC_ID_EVENT, numChars, msg, XRPC_FLAGS_CONTROL_CALL | XRPC_FLAGS_ASYNC_CALL, NULL, NULL) != XRPC_STATUS_OK ))
		return -1;

	return numChars;
}


/**********************************************************/
int FindInterfaceID(int interfaceID)
{
	int i, found = -1;

	/* check if this interface is registered */
	for (i = 0; i < XRPC_MAX_INTERFACES; i++)
	{
		if (XRPC_Interface[i].m_numFunctions < 0)
			continue;
		if (XRPC_Interface[i].m_ifID == interfaceID)
		{
			found = i;
			break;
		}
	}

	return found;
}


/**********************************************************/
int	PackCallBuf(XRPC_REMOTE_FUNC_CALL * call, int * callBufLen, char * callBuf)
{
	int offset = 0;

	/* for each struct field - copy it to call buffer, and convert byte order to correct endian if necessary */
	XRPC_CLIENT_MEMCPY(callBuf + offset, & (call->m_callerID), sizeof(call->m_callerID));
	XRPC_BYTES_TO_NET_ENDIAN(callBuf + offset, sizeof(call->m_callerID), 1);
	offset += sizeof(call->m_callerID);
	XRPC_CLIENT_MEMCPY(callBuf + offset, & (call->m_serverID), sizeof(call->m_serverID));
	XRPC_BYTES_TO_NET_ENDIAN(callBuf + offset, sizeof(call->m_serverID), 1);
	offset += sizeof(call->m_serverID);
	XRPC_CLIENT_MEMCPY(callBuf + offset, & (call->m_callHandle), sizeof(call->m_callHandle));
	XRPC_BYTES_TO_NET_ENDIAN(callBuf + offset, sizeof(call->m_callHandle), 1);
	offset += sizeof(call->m_callHandle);
	XRPC_CLIENT_MEMCPY(callBuf + offset, & (call->m_replyStatus), sizeof(call->m_replyStatus));
	XRPC_BYTES_TO_NET_ENDIAN(callBuf + offset, sizeof(call->m_replyStatus), 1);
	offset += sizeof(call->m_replyStatus);
	XRPC_CLIENT_MEMCPY(callBuf + offset, & (call->m_ifID), sizeof(call->m_ifID));
	XRPC_BYTES_TO_NET_ENDIAN(callBuf + offset, sizeof(call->m_ifID), 1);
	offset += sizeof(call->m_ifID);
	XRPC_CLIENT_MEMCPY(callBuf + offset, & (call->m_funcID), sizeof(call->m_funcID));
	XRPC_BYTES_TO_NET_ENDIAN(callBuf + offset, sizeof(call->m_funcID), 1);
	offset += sizeof(call->m_funcID);
	XRPC_CLIENT_MEMCPY(callBuf + offset, & (call->m_flags), sizeof(call->m_flags));
	XRPC_BYTES_TO_NET_ENDIAN(callBuf + offset, sizeof(call->m_flags), 1);
	offset += sizeof(call->m_flags);
	XRPC_CLIENT_MEMCPY(callBuf + offset, & (call->m_argListLen), sizeof(call->m_argListLen));
	XRPC_BYTES_TO_NET_ENDIAN(callBuf + offset, sizeof(call->m_argListLen), 1);
	offset += sizeof(call->m_argListLen);

	/* pack the arg list */
	if (call->m_argList != NULL && (char *) call->m_argList != (callBuf + offset)) /* optimization - if there is no arg list (e.g. error reply) or its in the same address */
	{
		/* copy arglist to buffer */
		/* NOTE: we could send the arglist as a separate message to save copying, but
		    that would add an extra message header and memcpy is faster then sending more bytes */
		XRPC_CLIENT_MEMCPY(callBuf + offset, call->m_argList, call->m_argListLen);
		offset += call->m_argListLen;
	}

	*callBufLen = offset;
	return 0;
}


/**********************************************************/
int	UnpackCallBuf(int callBufLen, char * callBuf, XRPC_REMOTE_FUNC_CALL * call)
{
	int offset = 0;
	/* for each struct field - convert byte order to correct endian if necessary, and copy it from call buffer */
	XRPC_BYTES_FROM_NET_ENDIAN(callBuf + offset, sizeof(call->m_callerID), 1);
	XRPC_CLIENT_MEMCPY(& (call->m_callerID), callBuf + offset, sizeof(call->m_callerID));
	offset += sizeof(call->m_callerID);
	XRPC_BYTES_FROM_NET_ENDIAN(callBuf + offset, sizeof(call->m_serverID), 1);
	XRPC_CLIENT_MEMCPY(& (call->m_serverID), callBuf + offset, sizeof(call->m_serverID));
	offset += sizeof(call->m_serverID);
	XRPC_BYTES_FROM_NET_ENDIAN(callBuf + offset, sizeof(call->m_callHandle), 1);
	XRPC_CLIENT_MEMCPY(& (call->m_callHandle), callBuf + offset, sizeof(call->m_callHandle));
	offset += sizeof(call->m_callHandle);
	XRPC_BYTES_FROM_NET_ENDIAN(callBuf + offset, sizeof(call->m_replyStatus), 1);
	XRPC_CLIENT_MEMCPY(& (call->m_replyStatus), callBuf + offset, sizeof(call->m_replyStatus));
	offset += sizeof(call->m_replyStatus);
	XRPC_BYTES_FROM_NET_ENDIAN(callBuf + offset, sizeof(call->m_ifID), 1);
	XRPC_CLIENT_MEMCPY(& (call->m_ifID), callBuf + offset, sizeof(call->m_ifID));
	offset += sizeof(call->m_ifID);
	XRPC_BYTES_FROM_NET_ENDIAN(callBuf + offset, sizeof(call->m_funcID), 1);
	XRPC_CLIENT_MEMCPY(& (call->m_funcID), callBuf + offset, sizeof(call->m_funcID));
	offset += sizeof(call->m_funcID);
	XRPC_BYTES_FROM_NET_ENDIAN(callBuf + offset, sizeof(call->m_argListLen), 1);
	XRPC_CLIENT_MEMCPY(& (call->m_flags), callBuf + offset, sizeof(call->m_flags));
	offset += sizeof(call->m_flags);
	XRPC_BYTES_FROM_NET_ENDIAN(callBuf + offset, sizeof(call->m_argListLen), 1);
	XRPC_CLIENT_MEMCPY(& (call->m_argListLen), callBuf + offset, sizeof(call->m_argListLen));
	offset += sizeof(call->m_argListLen);

 	/* optimization - do not copy arglist from received buffer - just update the pointer */
	call->m_argList = (XCHAR *) (callBuf + offset);
	offset += call->m_argListLen;

	/* offset can be shorter then transmission buffer len if it has padding or other data - but not shorter */
	if (offset > callBufLen)
		XLOG_MSG("UnpackCallBuf: WARNING - unpacked parameters len=%d doesnt match buffer len= %d \n\r", offset, callBufLen);

	return 0;
}


/**********************************************************/
XRPC_STATUS CallRemoteFunction(int interfaceID, int funcID, int argListLen, char * argList, int flags, int * replyArgListLen, char * replyArgList)
{
	XRPC_REMOTE_FUNC_CALL call;
	int callBufLen;
	static char callBuf[XRPC_MAX_CALL_BUF_SIZE];
	XRPC_STATUS res = XRPC_STATUS_OK;

	XLOG_MSG("CallRemoteFunction: calling remote func - interfaceID= %d, funcID= %d, argListLen= %d, flags= 0x%x\n\r",
		interfaceID, funcID, argListLen, flags);

	/*** local testing ***/
	/* *(replyArgList + argListLen - 2) = *(replyArgList + argListLen - 1) = 0;*/ /* normally this is the status*/
	/* *replyArgListLen = argListLen;*/
	/* return res; */
	/*****************/

	/* check params */
	if (XLOG_ERR( argListLen >= XRPC_MAX_ARG_LIST_SIZE ))
		return XRPC_STATUS_ARGLIST_OV;

	/* NOTE - we could use the SendRemoteCallMsg() function here, but we need to do
	some more stuff inside the semaphore - so its simpler to have separate code here */

	/* prevent other tasks from sending requests */
    if (XLOG_ERR( X_NDS_OS_RequestSemaphore(SendRequestSem) != X_NDS_OS_STATUS_OK ))
		return XRPC_STATUS_ERROR;

	/* init call structure */
	call.m_callHandle = NextRemoteCallHandle ++; /* must be inside a semaphore */
	call.m_callerID = MyCallerID;
	call.m_serverID = DestServerID;
	call.m_replyStatus = XRPC_STATUS_OK;
	call.m_ifID = interfaceID;
	call.m_funcID = funcID;
	call.m_flags = flags;
	call.m_argListLen = argListLen;
	call.m_argList = (XCHAR *) argList;

	/* prepare buffer for sending */
	PackCallBuf(& call, & callBufLen, callBuf);

	/* send call buffer */

	if (XLOG_ERR( XRemoteMsg_Send(callBufLen, callBuf) != XRMSG_STATUS_OK ))
	{
        XLOG_ERR( X_NDS_OS_ReleaseSemaphore(SendRequestSem) != X_NDS_OS_STATUS_OK );
		return XRPC_STATUS_COMM_ERROR;
	}


	XLOG_MSG("CallRemoteFunction: sent remote request, callHandle= %d, ifID= %d, funcID= %d, argListLen= %d, flags= 0x%x\n\r",
		call.m_callHandle, call.m_ifID, call.m_funcID, call.m_argListLen, call.m_flags);

	if (! (flags & XRPC_FLAGS_ASYNC_CALL))
		TasksWaitingForReply ++;  /* must be inside semaphore */

#ifndef SERIALIZE_REMOTE_CALLS
	/* allow other tasks to send requests */
    if (XLOG_ERR( X_NDS_OS_ReleaseSemaphore(SendRequestSem) != X_NDS_OS_STATUS_OK ))
		return XRPC_STATUS_ERROR;
#endif /* not SERIALIZE_REMOTE_CALLS */


	/* wait for call reply */
	if (! (flags & XRPC_FLAGS_ASYNC_CALL))
	{
		remoteCallHandle = call.m_callHandle;
		remoteReplyArgListLen = replyArgListLen; 
		remoteReplyArgList = replyArgList;
		BKNI_SetEvent_isr(hCallRemoteEvent);
#if 0
		/* wait for reply on call handle with timeout */
		res = WaitForCallReply(call.m_callHandle, RemoteCallTimeout, replyArgListLen, replyArgList);
		if (res != XRPC_STATUS_OK)
			XLOG_ERRMSG("CallRemoteFunction: WaitForCallReply failed for remote request callHandle= %d, ERROR= 0x%x\n\r", call.m_callHandle, res);
		else
			XLOG_MSG("CallRemoteFunction: got reply for remote request callHandle= %d\n\r", call.m_callHandle);
#endif
	}

#ifdef SERIALIZE_REMOTE_CALLS
	/* allow other tasks to send requests */
    if (XLOG_ERR( X_NDS_OS_ReleaseSemaphore(SendRequestSem) != X_NDS_OS_STATUS_OK ))
		return XRPC_STATUS_ERROR;
#endif /*SERIALIZE_REMOTE_CALLS*/

	XLOG_MSG("CallRemoteFunction: return %d\n\r",res);
	return res;
}


/**********************************************************/
XRPC_STATUS WaitForCallReply(int callHandle, int timeout, int * replyArgListLen, char * replyArgList)
{
	XRPC_STATUS res = XRPC_STATUS_OK;
	int replyFound = 0;
	unsigned long startTicks = X_NDS_OS_Get_Time_In_Ticks();
	unsigned long elapsedTicks = 0;
	unsigned long ticksToWait = timeout * X_NDS_OS_Time_Tick_Per_Sec() / 1000; /* convert from millisecs to ticks */

	XLOG_MSG("WaitForCallReply: waiting for reply for remote request callHandle= %d, timeout= %d, TasksWaitingForReply= %d\n\r",
		callHandle, timeout, TasksWaitingForReply);

	/* wait for a reply on the callHandle or for timeout to elapse */
	while (1)
	{

		/* wait for signal to check a reply or timeout */
        if (XLOG_ERR( X_NDS_OS_RequestSemaphore(CheckReplySem) != X_NDS_OS_STATUS_OK ))
			return XRPC_STATUS_ERROR;
		/* check the reply or timeout */
		/* check if last received reply callHandle matches callHandle */
		if (LastReply != NULL) /* if we have a reply, not a timeout */
		{
			XLOG_MSG("WaitForCallReply: task checking reply for callHandle= %d\n\r", callHandle);

			if (callHandle == LastReply->m_callHandle)
			{
				XLOG_MSG("WaitForCallReply: task found reply for callHandle= %d, TasksWaitingForReply= %d\n\r",
					callHandle, TasksWaitingForReply);

				replyFound = 1;
				res = LastReply->m_replyStatus;

				/* if call returned ok - copy reply arglist from reply for transfering returned parameters values */
				if (LastReply->m_replyStatus == XRPC_STATUS_OK)
				{
					if (replyArgListLen != NULL)
						*replyArgListLen = LastReply->m_argListLen;

					if (replyArgList != NULL)
						XRPC_CLIENT_MEMCPY(replyArgList, LastReply->m_argList, LastReply->m_argListLen);
				}
			}
		}

		/* compute elapsed time */
		elapsedTicks = X_NDS_OS_Get_Time_In_Ticks() - startTicks;

		if (replyFound || (ticksToWait != 0 && elapsedTicks > ticksToWait)  )
			TasksWaitingForReply --; /* mark that this task will not be waiting any more */

		/* check if this is the last task that has to be activated to check this reply */
		TasksToActivate --;
		if (TasksToActivate == 0)
		{
            if (XLOG_ERR( X_NDS_OS_ReleaseSemaphore(AllTasksActivatedSem) != X_NDS_OS_STATUS_OK ))
				return XRPC_STATUS_ERROR;
		}

		/* release semaphore for other tasks */
        if (XLOG_ERR( X_NDS_OS_ReleaseSemaphore(CheckReplySem) != X_NDS_OS_STATUS_OK ))
			return XRPC_STATUS_ERROR;

		if (replyFound || (ticksToWait != 0 && elapsedTicks > ticksToWait)  )
			break;


		/* we do not go to check the next reply until all tasks finished checking this one */

		/* wait for signal to go to next reply check */
        if (XLOG_ERR( X_NDS_OS_RequestSemaphore(CheckNextReplySem) != X_NDS_OS_STATUS_OK ))
			return XRPC_STATUS_ERROR;

		/* check if this is the last task that has to be activated again */
		TasksToActivate --;
		if (TasksToActivate == 0)
		{
          if (XLOG_ERR( X_NDS_OS_ReleaseSemaphore(AllTasksActivatedSem) != X_NDS_OS_STATUS_OK ))
				return XRPC_STATUS_ERROR;
		}

		/* release semaphore for other tasks */
        if (XLOG_ERR( X_NDS_OS_ReleaseSemaphore(CheckNextReplySem) != X_NDS_OS_STATUS_OK ))
			return XRPC_STATUS_ERROR;
	}/* while */

	if (replyFound)
		return res;

	if (ticksToWait != 0 && elapsedTicks > ticksToWait)
		return XRPC_STATUS_COMM_TIMEOUT;

	return XRPC_STATUS_OK;
}


/**********************************************************/
XRPC_STATUS ActivateAllWaitingTasksOnce(XRPC_REMOTE_FUNC_CALL * call)
{

#ifndef SERIALIZE_REMOTE_CALLS
	/* prevent other tasks from sending requests */
    if (XLOG_ERR( X_NDS_OS_RequestSemaphore(SendRequestSem) != X_NDS_OS_STATUS_OK ))
		return XRPC_STATUS_ERROR;
#endif /* not SERIALIZE_REMOTE_CALLS */

	/*** debug ***/
	/*XLOG_MSG("ActivateAllWaitingTasksOnce: TasksWaitingForReply= %d, reply= 0x%x\n", TasksWaitingForReply, call); */
	/************/
	LastReply = call; /* set the reply pointer to check for all waiting tasks, or NULL if no reply, to check timeouts */

	TasksToActivate = TasksWaitingForReply;
	if (TasksToActivate > 0) /* if any tasks are waiting */
	{
		/* signal to the waiting tasks that reply arrived */
        if (XLOG_ERR( X_NDS_OS_ReleaseSemaphore(CheckReplySem) != X_NDS_OS_STATUS_OK ))
			return XRPC_STATUS_ERROR;

		/* wait for the reply processing to finish */
        if (XLOG_ERR( X_NDS_OS_RequestSemaphore(AllTasksActivatedSem) != X_NDS_OS_STATUS_OK ))
			return XRPC_STATUS_ERROR;

		/* get semaphore for the next reply */
        if (XLOG_ERR( X_NDS_OS_RequestSemaphore(CheckReplySem) != X_NDS_OS_STATUS_OK ))
			return XRPC_STATUS_ERROR;
	}


	/*** debug ***/
	/*XLOG_MSG("ActivateAllWaitingTasksOnce: after checking reply, TasksWaitingForReply= %d\n", TasksWaitingForReply);*/
	/************/

	TasksToActivate = TasksWaitingForReply;
	if (TasksToActivate > 0) /* if any tasks are waiting */
	{
		/* signal to the waiting tasks that they can wait for the reply */
        if (XLOG_ERR( X_NDS_OS_ReleaseSemaphore(CheckNextReplySem) != X_NDS_OS_STATUS_OK ))
			return XRPC_STATUS_ERROR;

		/* wait for all the waiting tasks to pass */
        if (XLOG_ERR( X_NDS_OS_RequestSemaphore(AllTasksActivatedSem) != X_NDS_OS_STATUS_OK ))
			return XRPC_STATUS_ERROR;

		/* get semaphore for the next reply */
        if (XLOG_ERR( X_NDS_OS_RequestSemaphore(CheckNextReplySem) != X_NDS_OS_STATUS_OK ))
			return XRPC_STATUS_ERROR;
	}

#ifndef SERIALIZE_REMOTE_CALLS
	/* allow other tasks to send requests */
    if (XLOG_ERR( X_NDS_OS_ReleaseSemaphore(SendRequestSem) != X_NDS_OS_STATUS_OK ))
		return XRPC_STATUS_ERROR;
#endif /* not SERIALIZE_REMOTE_CALLS */

	return XRPC_STATUS_OK;
}


/**********************************************************/
XRPC_STATUS WaitToggleSem(void * sem)
{
	/* wait for the semaphore and then release it */
    if (XLOG_ERR( X_NDS_OS_RequestSemaphore(sem) != X_NDS_OS_STATUS_OK ))
		return XRPC_STATUS_ERROR;

    if (XLOG_ERR( X_NDS_OS_ReleaseSemaphore(sem) != X_NDS_OS_STATUS_OK ))
		return XRPC_STATUS_ERROR;

	return XRPC_STATUS_OK;
}


/**********************************************************/
XRPC_STATUS HandleFunctionReply(XRPC_REMOTE_FUNC_CALL * call)
{
	/*int i;
	XRPC_STATUS res;*/

	XLOG_MSG("HandleFunctionReply: received reply for callerID= %d, callHandle= %d, ifID= %d, funcID= %d, flags= 0x%x\n\r",
		call->m_callerID, call->m_callHandle, call->m_ifID, call->m_funcID, call->m_flags);

	/* activate the waiting tasks to check the received reply */
	return ActivateAllWaitingTasksOnce(call);
}


/**********************************************************/
XRPC_STATUS DoControlCall(XRPC_REMOTE_FUNC_CALL * call)
{
	XRPC_STATUS res = XRPC_STATUS_OK;
	int replyArgListLen = 0;

	XLOG_MSG("DoControlCall: executing call - callerID= %d, callHandle= %d, ifID= %d, funcID= %d, flags= 0x%x, argListLen= %d\n\r",
		call->m_callerID, call->m_callHandle, call->m_ifID, call->m_funcID, call->m_flags, call->m_argListLen);

	/*** MEANWHILE control calls contain only debug msgs that we have to log ***/

	/*** add a newline at the end if we have space, just in case there isn't one
	i = strlen(call->m_argList);
	if (i + 1 < XRPC_MAX_ARG_LIST_SIZE)
	{
		call->m_argList[i] = '\n';
		call->m_argList[i+1] = '\0';
		call->m_argListLen ++;
	}
	***/
	XLOG_MSG((char *) call->m_argList);


	/* if its not an async call - send a reply msg */
	if (! (call->m_flags & XRPC_FLAGS_ASYNC_CALL))
	{
		/* mark call buffer as a reply */
		call->m_flags |= XRPC_FLAGS_CALL_REPLY;
		call->m_replyStatus = res;

		/* check reply arguments list */
		if (res == XRPC_STATUS_OK)
			if (XLOG_ERR( replyArgListLen >= XRPC_MAX_ARG_LIST_SIZE ))
				res = XRPC_STATUS_ARGLIST_OV;

		/* add reply arguments list to call */
		if (res != XRPC_STATUS_OK) /* optimization - if there is an XRPC error, no point to send reply buffer */
		{
			call->m_argListLen = 0;
			call->m_argList = NULL;
		}
		else
		{
			call->m_argListLen = replyArgListLen;
			/*** optimization - see above ***
			call->m_argList = replyArgList;
			***/
		}

		XLOG_ERR( SendRemoteCallMsg(call) != XRPC_STATUS_OK );
	}

	return res;
}


/**********************************************************/
XRPC_STATUS DoFunctionCall(XRPC_REMOTE_FUNC_CALL * call)
{
	XRPC_STATUS res = XRPC_STATUS_OK;
	int i;
	XRPC_FUNC_TYPE * func;
	int replyArgListLen = 0;
	/*** optimization - see below ***
	XCHAR replyArgList[XRPC_MAX_ARG_LIST_SIZE];
	***/

	/*** debug ***/
	/* time stamp */
	/* X_NDS_OS_Get_Time_In_Ticks */

	XLOG_MSG("DoFunctionCall: executing call - callerID= %d, callHandle= %d, ifID= %d, funcID= %d, flags= 0x%x, argListLen= %d\n\r",
		call->m_callerID, call->m_callHandle, call->m_ifID, call->m_funcID, call->m_flags, call->m_argListLen);
	/***/

/* #define TEST_XRPC_ONLY */
#ifdef TEST_XRPC_ONLY /* test the XRPC mechanism without calling registered functions */
	/* mark call buffer as a reply */
	call->m_flags |= XRPC_FLAGS_CALL_REPLY;
	call->m_replyStatus = res;
	XLOG_ERR( SendRemoteCallMsg(call) != XRPC_STATUS_OK );
	return res;
#endif /*TEST_XRPC_ONLY*/

	/* find the function interface */
	i = FindInterfaceID(call->m_ifID);
	if (i < 0)
	{
		XLOG_ERRMSG("DoFunctionCall: illegal interface ID - callerID= %d, callHandle= %d, ifID= %d, funcID= %d, flags= 0x%x\n\r",
			call->m_callerID, call->m_callHandle, call->m_ifID, call->m_funcID, call->m_flags);
		res = XRPC_STATUS_IF_UNDEFINED;
	}

	/* check if its a legal function id in this interface */
	if (res == XRPC_STATUS_OK)
	{
//		if ( (call->m_funcID < 0) || (call->m_funcID >= XRPC_Interface[i].m_numFunctions))
		if (call->m_funcID >= XRPC_Interface[i].m_numFunctions)
		{
			XLOG_ERRMSG("DoFunctionCall: illegal function ID - callerID= %d, callHandle= %d, ifID= %d, funcID= %d, flags= 0x%x\n\r",
				call->m_callerID, call->m_callHandle, call->m_ifID, call->m_funcID, call->m_flags);
			res = XRPC_STATUS_FUNC_UNDEFINED;
		}
	}
	/* check the function pointer */
	if (res == XRPC_STATUS_OK)
	{
		if (call->m_funcID == XRPC_FUNC_ID_EVENT) /* its an event */
			func = XRPC_Interface[i].m_funcTable[ XRPC_FUNC_ID_EVENT ];
		else /* its a function call */
			func = XRPC_Interface[i].m_funcTable[ call->m_funcID ];


		if (func == NULL)
		{
			XLOG_ERRMSG("DoFunctionCall: null function pointer - callerID= %d, callHandle= %d, ifID= %d, funcID= %d, flags= 0x%x\n\r",
				call->m_callerID, call->m_callHandle, call->m_ifID, call->m_funcID, call->m_flags);
			res = XRPC_STATUS_FUNC_UNDEFINED;
		}
	}

	/* call the function */
	if (res == XRPC_STATUS_OK)
	{
		/* optimization - we use the same buffer for the function reply arguments to save copying it to the call buffer for sending reply */
		res = (* func)(call->m_argListLen, call->m_argList, & replyArgListLen, /*replyArgList*/ call->m_argList);
	}

	/* if its not an async call - send a reply msg */
	if (! (call->m_flags & XRPC_FLAGS_ASYNC_CALL))
	{
		/* mark call buffer as a reply */
		call->m_flags |= XRPC_FLAGS_CALL_REPLY;
		call->m_replyStatus = res;

		/* check reply arguments list */
		if (res == XRPC_STATUS_OK)
			if (XLOG_ERR( replyArgListLen >= XRPC_MAX_ARG_LIST_SIZE ))
				res = XRPC_STATUS_ARGLIST_OV;

		/* add reply arguments list to call */
		if (res != XRPC_STATUS_OK) /* optimization - if there is an XRPC error, no point to send reply buffer */
		{
			call->m_argListLen = 0;
			call->m_argList = NULL;
		}
		else
		{
			call->m_argListLen = replyArgListLen;
			/*** optimization - see above ***
			call->m_argList = replyArgList;
			***/
		}

		XLOG_ERR( SendRemoteCallMsg(call) != XRPC_STATUS_OK );
	}

	return res;
}


/**********************************************************/
XRPC_STATUS SendRemoteCallMsg(XRPC_REMOTE_FUNC_CALL * call)
{
	int callBufLen;
	static char callBuf[XRPC_MAX_CALL_BUF_SIZE];



	XLOG_MSG("SendRemoteCallMsg: sending remote msg - callHandle= %d, ifID= %d, funcID= %d, argListLen= %d, flags= 0x%x\n\r",
		call->m_callHandle, call->m_ifID, call->m_funcID, call->m_argListLen, call->m_flags);

	PackCallBuf(call, & callBufLen, callBuf);

	/* prevent other tasks from sending requests */
    if (XLOG_ERR( X_NDS_OS_RequestSemaphore(SendRequestSem) != X_NDS_OS_STATUS_OK ))
		return XRPC_STATUS_ERROR;

	/* send buffer */

	if (XLOG_ERR( XRemoteMsg_Send(callBufLen, callBuf) != XRMSG_STATUS_OK ))
	{
        XLOG_ERR( X_NDS_OS_ReleaseSemaphore(SendRequestSem) != X_NDS_OS_STATUS_OK );
		return XRPC_STATUS_ERROR;
	}

//	XLOG_MSG("SendRemoteCallMsg: sent remote reply - callHandle= %d, ifID= %d, funcID= %d, argListLen= %d, flags= 0x%x\n\r",
//		call->m_callHandle, call->m_ifID, call->m_funcID, call->m_argListLen, call->m_flags);

	/* allow other tasks to send requests */
    if (XLOG_ERR( X_NDS_OS_ReleaseSemaphore(SendRequestSem) != X_NDS_OS_STATUS_OK ))
		return XRPC_STATUS_ERROR;

	return XRPC_STATUS_OK;
}


/**********************************************************/
void CommListenTask(void *foo)
/*
 * DESCRIPTION: This task reads communication XRPC messages - requests and replies for requests and executes them
 *
 * RETURNS: void
 *
 * PARAMETERS:
 */
{
	XRPC_STATUS res;
	int callBufLen;
	char callBuf[XRPC_MAX_CALL_BUF_SIZE];

	XLOG_MSG("CommListenTask(): starting\r\n");

      /* Added here to remove warning. */
      res = (XRPC_STATUS)foo;
        
	/* wait for start signal */
	if (XLOG_ERR( WaitToggleSem(SendRequestSem) != XRPC_STATUS_OK ))
		return;

	while(! CommListenTaskStopFlag)
	{

			/* read data packet */
	//		if (XLOG_ERR( XRemoteMsg_Recv(sizeof(callBuf), callBuf, & callBufLen) != XRMSG_STATUS_OK ))
	//			continue; /*return ;*/ /*XRPC_STATUS_ERROR;*/
		if (XLOG_ERR( XRemoteMsg_Recv(sizeof(callBuf), callBuf, & callBufLen) == XRMSG_STATUS_OK ))
		{
			UnpackCallBuf(callBufLen, callBuf, & LastReceivedCall);

			/* if its a reply to my call */
			if ( (LastReceivedCall.m_flags & XRPC_FLAGS_CALL_REPLY) &&
				(LastReceivedCall.m_callerID == MyCallerID || LastReceivedCall.m_callerID == XRPC_SERVER_ID_ANY) )
			{
	  			res = HandleFunctionReply( & LastReceivedCall);
				if (res != XRPC_STATUS_OK)
				{
					XLOG_ERRMSG("CommListenTask: HandleFunctionReply failed, callerID= %d, callHandle= %d, ifID= %d, funcID= %d, flags= 0x%x\n\r",
						LastReceivedCall.m_callerID, LastReceivedCall.m_callHandle, LastReceivedCall.m_ifID, LastReceivedCall.m_funcID, LastReceivedCall.m_flags);
				}
			}
			else
			/* if its a request to me or any server */
			if ( (!(LastReceivedCall.m_flags & XRPC_FLAGS_CALL_REPLY)) &&
				(LastReceivedCall.m_serverID == MyCallerID || LastReceivedCall.m_serverID == XRPC_SERVER_ID_ANY) )
			{
				if (LastReceivedCall.m_flags & XRPC_FLAGS_CONTROL_CALL) /* its an XRPC control call */
					res = DoControlCall(& LastReceivedCall);
				else
					res = DoFunctionCall(& LastReceivedCall);

				if (res != XRPC_STATUS_OK)
				{
					XLOG_ERRMSG("CommListenTask: DoFunctionCall failed, callerID= %d, callHandle= %d, ifID= %d, funcID= %d, flags= 0x%x\n\r",
						LastReceivedCall.m_callerID, LastReceivedCall.m_callHandle, LastReceivedCall.m_ifID, LastReceivedCall.m_funcID, LastReceivedCall.m_flags);
				}
			}
		}
	}/* while */

}

void RemoteEventTask(void *foo)
/*
 * DESCRIPTION: This task reads communication XRPC messages - requests and replies for requests and executes them
 *
 * RETURNS: void
 *
 * PARAMETERS:
 */
{
	XRPC_STATUS res;

	XLOG_MSG("RemoteEventTask(): starting\r\n");

      /* Added here to remove warning. */
      res = (XRPC_STATUS)foo;
        
	/* wait for start signal */
	if (XLOG_ERR( WaitToggleSem(SendRequestSem) != XRPC_STATUS_OK ))
		return;

	while(! RemoteEventTaskStopFlag)
	{
		XRPC_STATUS res = XRPC_STATUS_OK;
		HDI_STATUS rc;
				BKNI_Sleep(100);

		rc = BKNI_WaitForEvent(hCallRemoteEvent, BKNI_INFINITE);
		if (rc != BERR_SUCCESS) {
			continue;
		}

		if (hCallRemoteEvent == NULL) {
			while (hCallRemoteEvent == NULL) {
				BKNI_Sleep(100);
			}
			continue;
		}
		
		res = WaitForCallReply(remoteCallHandle, RemoteCallTimeout, remoteReplyArgListLen, remoteReplyArgList);
		if (res != XRPC_STATUS_OK)
			XLOG_ERRMSG("CallRemoteFunction: WaitForCallReply failed for remote request callHandle= %d, ERROR= 0x%x\n\r", remoteCallHandle, res);
		else
			XLOG_MSG("CallRemoteFunction: got reply for remote request callHandle= %d\n\r", remoteCallHandle);
	}/* while */

}

/**********************************************************/
void TimerTask(void *foo)
/*
 * DESCRIPTION: This task periodically wakes up the taskas that are waiting for reply, to allow them to check for timeouts.
 *
 * RETURNS: void
 *
 * PARAMETERS:
 */
{
      int dummyVar;
	unsigned long timerResolutionTicks = WAIT_TIMER_RESOLUTION_MS * X_NDS_OS_Time_Tick_Per_Sec() / 1000; /* convert from millisecs to ticks */
        
      dummyVar = (int)foo;

	XLOG_MSG("TimerTask(): starting, WAIT_TIMER_RESOLUTION_MS= %d\n\r", WAIT_TIMER_RESOLUTION_MS);

	/* wait for start signal */
	if (XLOG_ERR( WaitToggleSem(SendRequestSem) != XRPC_STATUS_OK ))
		return;

	while(! TimerTaskStopFlag)
	{
		X_NDS_OS_Time_Delay(timerResolutionTicks);

		if (XLOG_ERR( ActivateAllWaitingTasksOnce(NULL) != XRPC_STATUS_OK ))
			return;
	}
}

void Xlog_Print( const char *format, ...)
{
	va_list	marker;
    void    *parm[15];
	int		i;
	static unsigned char debug_string[500];


		va_start( marker, format );

        for (i=0; i<15; i++) {
			parm[i] = va_arg(marker, char *);
		}

		sprintf((void*)debug_string, format,
				parm[0], parm[1], parm[2], parm[3], parm[4],
                parm[5], parm[6], parm[7], parm[8], parm[9],
                parm[10], parm[11], parm[12], parm[13], parm[14] );
                
#ifdef WIN32
			printf(debug_string);
#else
#ifdef __LINUX__
//			printf(debug_string);
#else
            XMW_Printf(debug_string);
#endif            
#endif
        va_end( marker );

	return;
}

