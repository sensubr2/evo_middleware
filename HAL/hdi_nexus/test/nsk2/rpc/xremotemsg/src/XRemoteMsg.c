/***************************************************************************
 *     Copyright (c) 2005, Broadcom Corporation
 *     All Rights Reserved
 *     Confidential Property of Broadcom Corporation
 *
 *  THIS SOFTWARE MAY ONLY BE USED SUBJECT TO AN EXECUTED SOFTWARE LICENSE
 *  AGREEMENT  BETWEEN THE USER AND BROADCOM.  YOU HAVE NO RIGHT TO USE OR
 *  EXPLOIT THIS MATERIAL EXCEPT SUBJECT TO THE TERMS OF SUCH AN AGREEMENT.
 *
 * $brcm_Workfile: $
 * $brcm_Revision: $
 * $brcm_Date:$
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
 *  Description         : XRemoteMsg implementation
 *
 *
 * Revision History:
 *
 * $brcm_Log: $
 *
 *
 ***************************************************************************/

/**********************************************************/
/*        INCLUDE FILES        */
/**********************************************************/

/* system include files */
#include <stdio.h>
#include <memory.h>
#ifdef _MBCS
/* microsoft specific */
#include <memory.h>
/* define using C conditional expression (?:) and not with OR (||)  - some compilers produce warnings on || if the vaule is not used */
#endif
/* application include files */
#include "xporting.h"
#include "XtvTypes.h"

#define XLOG_DEFAULT_MSG_PREFIX "XRemoteMsg" /* for logged msgs prefix */
#include "XCom.h"
#include "XComRcv.h"
#include "XComSend.h"
#include "Xlog.h"
#include "XRemoteMsg.h"

#define XDEBUG_ASSERT(expression) { if (!(expression))\
	{\
		printf("Assertion faild on %s", #expression);\
		abort();\
		}\
		}


/* Peter's RPC profiling */
#ifdef EXTERN
#undef EXTERN
#endif

#define EXTERN
#include <stdlib.h>

#define RPC_STAGE_A 'A'
#define RPC_STAGE_B 'B'
#define RPC_STAGE_C 'C'
#define RPC_STAGE_D 'D'
#define RPC_STAGE_E 'E'
#define RPC_STAGE_F 'F'
#define RPC_STAGE_G 'G'
#define RPC_STAGE_H 'H'
#define RPC_STAGE_I 'I'
#define RPC_STAGE_J 'J'
#define RPC_STAGE_K 'K'
#define RPC_STAGE_L 'L'
#define RPC_STAGE_M 'M'
#define RPC_STAGE_N 'N'
#define RPC_STAGE_O 'O'
#define RPC_STAGE_P 'P'
#define RPC_STAGE_Q 'Q'
#define RPC_STAGE_R 'R'
#define RPC_STAGE_S 'S'
#define RPC_STAGE_T 'T'
#define RPC_STAGE_U 'U'
#define RPC_STAGE_V 'V'
#define RPC_STAGE_W 'W'
#define RPC_STAGE_X 'X'
#define RPC_STAGE_Y 'Y'
#define RPC_STAGE_Z 'Z'
#define RPC_STAGES (RPC_STAGE_Z-'Z'+1)

#define FUNCTION_NAME_LENGTH 256
#define MAXIMUM_TIME_TICKS 256

EXTERN unsigned long timer_info[MAXIMUM_TIME_TICKS];
EXTERN unsigned char fnames[FUNCTION_NAME_LENGTH][MAXIMUM_TIME_TICKS];
EXTERN unsigned char stages[MAXIMUM_TIME_TICKS];
EXTERN unsigned idx;

#define ADD_RPC_TIME_RECORD(fname,stage,tick) {\
	stages[idx] = stage;\
	memcpy(fnames[idx],fname,FUNCTION_NAME_LENGTH-1);\
	timer_info[idx] = tick;\
	idx++;\
	if (idx==MAXIMUM_TIME_TICKS)\
		idx = 0;\
}

#define PRINT_RPC_TIMES {\
	int i;\
	for (i=0;i<idx;i++)\
	{\
		printf("Function %s, stage %c, tick = %lu\n\r",fnames[i],stages[i],timer_info[i]);\
	}\
	idx=0;\
	NDS_RPC_PRINT(("Ticks in second = %lu\n\r",NDS_OS_Time_Tick_Per_Sec()));\
}
/* end RPC profiling */
/**********************************************************/
/*        GLOBAL DEFINITIONS AND VARIABLES        */
/**********************************************************/

static const char *VersionString = "@(#)XRemoteMsg: version 1.00a "__DATE__" " __TIME__; /* version string for WHAT.COM */


/* sent messages padding buffer - on some machines padding the buffer to a size of modulo 8 bytes improves performace greatly */
#define MSG_PAD_LEN		8
/*static char Padding[MSG_PAD_LEN];*/


/* optimization - if we don't have enough semaphores and we can make this thread-safe without them */
/*#define USE_SEMAPHORES*/
#ifdef USE_SEMAPHORES /* optimization - we don't have enough semaphores */
static void * CommSendSem, * CommRecvSem; /* communication send and receive sems */
#endif /*USE_SEMAPHORES*/

#define XRMSG_SYNC_BYTE		0x74		/* messages sync byte */


/**********************************************************/
/*        FUNCTION DECLARATIONS        */
/**********************************************************/
#if 0
static int DumpMemBuf(int len, char * buf);
#endif

/**********************************************************/
/*        FUNCTIONS        */
/**********************************************************/

/**********************************************************/
#ifdef SOCKET_GLUE_CLIENT
XRMSG_STATUS XRemoteMsg_Init(int port, char* server_ip)
#else
XRMSG_STATUS XRemoteMsg_Init(int port)
#endif
{
	XSTATUS	status;

	XLOG_MSG(VersionString);
	XLOG_MSG("XRemoteMsg_Init: port= %d\n\r", port);

	/* Initialize the communication module */
#ifdef SOCKET_GLUE_CLIENT	
	status = XCOM_Init(sizeof(XREMOTE_MSG), server_ip);
#else
	status = XCOM_Init(sizeof(XREMOTE_MSG));
#endif	
	if(status != X_OK) {
        XLOG_MSG("XRemoteMsg_Init: XCOM_Init failed!!!\n\r");
		return (XRMSG_STATUS)X_ERROR;
	}
#ifdef USE_SEMAPHORES /* for optimization - if we don't have enough semaphores */
	/* create communication read/write semaphores */
    if (XLOG_ERR( NDS_OS_CreateSemaphore(& CommSendSem, 1) != NDS_OS_STATUS_OK ))
		return XRMSG_STATUS_ERROR;
    if (XLOG_ERR( NDS_OS_CreateSemaphore(& CommRecvSem, 1) != NDS_OS_STATUS_OK ))
		return XRMSG_STATUS_ERROR;
#endif /*USE_SEMAPHORES*/

	/* WORKAROUND: Added because of a communication bug on UEC box */
    /*XCOM_Send(dummy);*/

	return XRMSG_STATUS_OK;
}

/**********************************************************/
XRMSG_STATUS XRemoteMsg_Shut()
{
	XLOG_MSG("XRemoteMsg_Shut!\n\r");

	return XRMSG_STATUS_OK;
}

/**********************************************************/
XRMSG_STATUS XRemoteMsg_Send(int msgLen, char * msg)
{
#ifdef USE_SEMAPHORES
	int				semCleanup = 0; /* flag to mark that semaphore cleanup is needed */
#endif
	XSTATUS			status;
    XUCHAR          comMsg[sizeof(XREMOTE_MSG)];
	XUSHORT			tmpLen;
	XUSHORT			lenLeft = (XUSHORT)msgLen;
	XUSHORT			currPos = 0;

#ifdef USE_SEMAPHORES
    if (XLOG_ERR( NDS_OS_RequestSemaphore(CommSendSem) != NDS_OS_STATUS_OK ))
		return XRMSG_STATUS_ERROR;
	sem_cleanup = 1; /* if the request is successful - raise the flag in case of an error */
#endif /*USE_SEMAPHORES*/

	while ( lenLeft > 0 )
	{
		if ( lenLeft <= XREMOTE_MSG_DATA_LEN )
		{
			tmpLen    = lenLeft;
			comMsg[2] = 1; /* Set msg isLast */
		}
		else
		{
			tmpLen = XREMOTE_MSG_DATA_LEN;
			comMsg[2] = 0; /* Another msg will folow */
		}
		/* Set msg Length */
		comMsg[1] = (XUCHAR) tmpLen & 0x00FF;
		comMsg[0] = (XUCHAR) ((tmpLen) >> 8);

		/* Set msg Data */
		memcpy((void*)&comMsg[3], (void*)&msg[currPos], tmpLen);

		currPos += tmpLen;
		lenLeft -= tmpLen;
        
		/* Send the message */
		status = XCOM_Send( comMsg );
		if(status != X_OK) {
	        XLOG_MSG("XRemoteMsg_Send: XCOM_Send failed!!!\n\r");
			return (XRMSG_STATUS)X_ERROR;
		}
	}

#ifdef USE_SEMAPHORES
    if (XLOG_ERR( NDS_OS_ReleaseSemaphore(CommSendSem) != NDS_OS_STATUS_OK ))
		goto ErrorOccured;
	semCleanup = 0; /* if the release was successful - take down the flag */
#endif /*USE_SEMAPHORES*/

	{
    XLOG_MSG("\n\rXRemoteMsg_Send done at %d time in ticks !!!!!!!!!!!!!!!\n\r", NDS_OS_Get_Time_In_Ticks());
	}
	
	return XRMSG_STATUS_OK;

	/**************The label is referenced only when USE_SEMAPHORES is defined********/
#ifdef USE_SEMAPHORES
ErrorOccured:
	XLOG_ERRMSG("XRemoteMsg_Send failed");
	/* cleanup */
	if (semCleanup)
        XLOG_ERR( NDS_OS_ReleaseSemaphore(CommSendSem) != NDS_OS_STATUS_OK );
#endif /*USE_SEMAPHORES*/

	return XRMSG_STATUS_ERROR;
}


/**********************************************************/
XRMSG_STATUS XRemoteMsg_Recv(int bufSize, char * buf, int * msgLen)
{
#ifdef USE_SEMAPHORES
	int				semCleanup = 0; /* flag to mark that semaphore cleanup is needed */
#endif
	XSTATUS			status;
	XUCHAR			xremoteMsg[sizeof(XREMOTE_MSG)] = {0};
	XUSHORT			tmpLen;
	/*XUSHORT			totalLen = 0;*/
	/*XUCHAR			isLastMsg = 0;*/
	XUSHORT			currPos = 0;

#ifdef XRMSG_REMOTE_DEBUG
	char temp[128];
#endif /* XRMSG_REMOTE_DEBUG */

#ifdef USE_SEMAPHORES
    if (XLOG_ERR( NDS_OS_RequestSemaphore(CommRecvSem) != NDS_OS_STATUS_OK ))
		return XRMSG_STATUS_ERROR;
	sem_cleanup = 1; /* if the request is successful - raise the flag in case of an error */
#endif /*USE_SEMAPHORES*/

	*msgLen				= 0;
	while ( !xremoteMsg[2] )
	{
		/* Send the message */
		status = XCOM_Receive( (XUCHAR*)&xremoteMsg );
		if(status != X_OK) {
	        XLOG_MSG("XRemoteMsg_Recv: XCOM_Recieve failed!!!\n\r");
			return (XRMSG_STATUS)X_ERROR;
		}

		/* Get msg Length */
		tmpLen = (xremoteMsg[0] & 0x00FF);
		tmpLen = (tmpLen * 256) + (xremoteMsg[1] & 0x00FF);

		/* Get msg isLastMsg */
		/*xremoteMsg.isLast = (XUCHAR*)&xremoteMsg[2];*/

		/* Get msg Data */
		XDEBUG_ASSERT(bufSize>tmpLen); /* verify that we have enough memory in the target */
		
		memcpy((void*)&buf[currPos], (void*)&xremoteMsg[3], tmpLen);

		currPos += tmpLen;        
	}

	*msgLen += currPos;

#ifdef USE_SEMAPHORES
    if (XLOG_ERR( NDS_OS_ReleaseSemaphore(CommRecvSem) != NDS_OS_STATUS_OK ))
		goto ErrorOccured;
	semCleanup = 0; /* if the release was successful - take down the flag */
#endif /*USE_SEMAPHORES*/

	{
	  XLOG_MSG("\n\rXRemoteMsg_Recv done at %d time in ticks !!!!!!!!!!!!!!!\n\r", NDS_OS_Get_Time_In_Ticks());
	}

	return XRMSG_STATUS_OK;

	/**************The label is referenced only when USE_SEMAPHORES is defined********/
#ifdef USE_SEMAPHORES
ErrorOccured:
	XLOG_ERRMSG("XRemoteMsg_Recv failed");

	/* cleanup */
	if (semCleanup)
        XLOG_ERR( NDS_OS_ReleaseSemaphore(CommRecvSem) != NDS_OS_STATUS_OK );
#endif /*USE_SEMAPHORES*/

	return XRMSG_STATUS_ERROR;
}


/**********************************************************/
void XRemoteMsg_TransposeBytes(char * startPtr, int elSize, int numEls)
{
	int i;
	char temp;
	char * bytes = startPtr;

	/* for optimization (yes, yes, just to save a goto) - put the for loop inside the cases */
	switch (elSize)
	{
	case 1: /* no transpose in 1 byte */
		break;
	case 2:
		for (i = 0; i < numEls; i++, bytes += elSize)
		{
			temp = *bytes; *bytes = *(bytes + 1); *(bytes + 1) = temp;
		}
		break;
	case 4:
		for (i = 0; i < numEls; i++, bytes += elSize)
		{
			temp = *bytes; *bytes = *(bytes + 3); *(bytes + 3) = temp;
			temp = *(bytes + 1); *(bytes + 1) = *(bytes + 2); *(bytes + 2) = temp;
		}
		break;
	case 8:
		for (i = 0; i < numEls; i++, bytes += elSize)
		{
			temp = *bytes; *bytes = *(bytes + 7); *(bytes + 7) = temp;
			temp = *(bytes + 1); *(bytes + 1) = *(bytes + 6); *(bytes + 6) = temp;
			temp = *(bytes + 2); *(bytes + 2) = *(bytes + 5); *(bytes + 5) = temp;
			temp = *(bytes + 3); *(bytes + 3) = *(bytes + 4); *(bytes + 4) = temp;
		}
		break;
	default:
		XLOG_ERRMSG("XRPC_TransposeBytes: cant handle elSize= %d\n\r", elSize);
		break;
	}
}


/**********************************************************/
#if 0
int DumpMemBuf(int len, char * buf)
{
	int i;

#ifdef OTV_ENV
#define DUMP		o_printf
#else
#define DUMP		printf
#endif

	for (i = 0; i < len; i++)
	{
		if ((i & 0x07) == 0) DUMP("\n%4d:", i);
		DUMP("%4x", buf[i] & 0xff);
	}
	DUMP("\n\n");

	return 0;
}
#endif

