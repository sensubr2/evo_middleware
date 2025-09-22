


/*****************************************************************************\
  \Include files
\*****************************************************************************/
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include "xtvtypes.h"
#include "xporting.h"
#include "xcom.h"
#include "xcomsend.h"
#include "xcomrcv.h"
#include "ndscomglue.h"
#include "priorities.h"
#include "xhdebug.h"


/*****************************************************************************\
  \Definitions
\*****************************************************************************/
#define FILE_NAME	   		"$Workfile: xcomsend.c $"
#define FILE_REVISION  		"$Revision: 1 $"
#define FILE_DATE			"$Date: 6/21/05 10:06a $"

#define	_GROUP_ID_           XDEBUG_G_HARM
#define	_FILE_NAME_         "xcomsend.c"

/*****************************************************************************\
  \Constants
\*****************************************************************************/
static const char *HelloString		= FILE_DATE" "FILE_REVISION" "FILE_NAME;

/*****************************************************************************\
  \Global Variables
\*****************************************************************************/
static XULONG		XComSendHandle;
static XULONG		OneSec;
static XUCHAR		XComSendMsgQueue[XCOM_MSG_QUEUE_SIZE][XCOM_MAX_MSG_SIZE];
static XULONG		XComSendPushIdx;
static XULONG		XComSendPullIdx;
static XBOOL		XComSendOverload;
static XULONG		XComSendMaxMsgSize;
static XBOOL   		XComSendInitialized;

/*****************************************************************************\
  \Local Functions prototypes
\*****************************************************************************/
static XSTATUS XComSendTask		( void );

static XSTATUS XComSendPushMsg	( XUCHAR *msg );

static XSTATUS XComSendPullMsg	( XUCHAR *msg );


/*****************************************************************************\
  \Public Function bodies
\*****************************************************************************/

/*===========================================================================*/
XSTATUS XCOM_SEND_Init(XULONG msgSize)
{
	int prtStat;

        XDEBUG_FLD_LOG_1_HARM(NOLOG, DBG_MOD_COMM, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG,"XCOM_SEND_Init(msgSize=%d).", msgSize);
	if (XComSendInitialized)
	{
        XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_COMM, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG,"HARM_SEND_Init: Already initialized!!!");
		return X_ERROR;
	}

	OneSec = X_NDS_OS_Time_Tick_Per_Sec();
        XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_COMM, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG,"HARM_SEND_Init: Creating \"XComSend\" Process.");

	XComSendMaxMsgSize 	= msgSize;

	/* Create the send process */
	prtStat = X_NDS_OS_CreateProcess("XComSend",
                                    (X_NDS_OS_MAIN_FUNCTION*)XComSendTask,
									XTVHARMONIZER_PRIORITY_1,
									XCOM_TASK_STACK_SIZE,
									XCOM_TASK_QUEUE_SIZE,
									sizeof(unsigned long),
									&XComSendHandle);
	if(prtStat != X_NDS_OS_STATUS_OK)
	{
                XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_COMM, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG,"HARM_SEND_Init: Creation of ""XComSend"" Process failed!!!");
		return X_ERROR;
	}

	XComSendInitialized = XTRUE;

	return X_OK;
}

/*===========================================================================*/
XSTATUS XCOM_SEND_Message( XUCHAR *msg )
{
	XSTATUS 	status;
    XULONG      internalMsg = 0;
	int 		prtStat;

	/* First thing is to push the message to the send queue */
	status = XComSendPushMsg( msg );
	if(status != X_OK)
	{
                XDEBUG_FLD_LOG_1_HARM(NOLOG, DBG_MOD_COMM, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG,"HARM_SEND_Message: XComSendPushMsg failed!  status[%d]", status);
		return X_ERROR;
	}

	/* no we notify the send module we have a message to be sent */
	prtStat = X_NDS_OS_Send_Message (XComSendHandle, internalMsg);
	if(prtStat != X_NDS_OS_STATUS_OK)
	{
                XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_COMM, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG,"HARM_SEND_Message: X_NDS_OS_Send_Message failed!!!");
		return X_ERROR;
	}

	return X_OK;
}

/*****************************************************************************\
  \Local Function bodies
\*****************************************************************************/

/*---------------------------------------------------------------------------*/
static XSTATUS XComSendTask(void)
/*!<
  \Description: main communication SEND module task
  \Parameters:
		None.
  \Returns:
		XH_OK if succes or other if failed
\*---------------------------------------------------------------------------*/
{
    XBOOL       xTRUE = XTRUE;
	int	  		prtStat;
	XULONG		internalMsg;
	XSTATUS 	status;
	XUCHAR		comMsg[XCOM_MAX_MSG_SIZE];

	XCOM_WaitFireUp();
        XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_COMM, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG,"XComSendTask() - Fired Up.");

	while(xTRUE)
	{
		/* Each receive iteration starts from receivng an internal message saying we have data to be sent */
		prtStat = X_NDS_OS_Get_Message( XComSendHandle, &internalMsg );
		if(prtStat != X_NDS_OS_STATUS_OK)
		{
                        XDEBUG_FLD_LOG_1_HARM(NOLOG, DBG_MOD_COMM, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG,"XComSendTask: X_NDS_OS_Get_Message failed!  status[%d]", prtStat);
			continue;
		}

		/* so, we pull a message from the send queue */
		status = XComSendPullMsg( comMsg );
		if(status != X_OK)
		{
                        XDEBUG_FLD_LOG_1_HARM(NOLOG, DBG_MOD_COMM, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG,"XComSendTask: XComSendPullMsg failed!  status[%d]", status);
			return X_ERROR;
		}

		/* and send it */
		status = NDSCOM_SendMsg( comMsg );
		/*status = X_OK;*/
		if(status != X_OK)
		{
                        XDEBUG_FLD_LOG_1_HARM(NOLOG, DBG_MOD_COMM, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG,"XComSendTask: NDSCOM_SendMsg failed!  status[%d]", status);
			return X_ERROR;
		}
	}

	/* For Compiler satisfication ! */
    return X_ERROR;
}

/*---------------------------------------------------------------------------*/
static XSTATUS XComSendPushMsg( XUCHAR *msg )
/*!<
  \Description: Push a message in the communication SEND module queue
  \Parameters:
		msg - pointer to the message to push.
  \Returns:
		XH_OK if succes or other if failed
\*---------------------------------------------------------------------------*/
{
	while((XComSendPushIdx == XComSendPullIdx) && XComSendOverload)
	{
		X_NDS_OS_Time_Delay (3 * OneSec);
	}

	memcpy( (void*)&XComSendMsgQueue[XComSendPushIdx], (void*)msg, (int)XComSendMaxMsgSize );
	XComSendPushIdx++;
	XComSendPushIdx 	= XComSendPushIdx & (XCOM_MSG_QUEUE_SIZE - 1);
	XComSendOverload	= XTRUE;

	return X_OK;
}


/*---------------------------------------------------------------------------*/
static XSTATUS XComSendPullMsg( XUCHAR *msg )
/*!<
  \Description: Pull a message from the communication SEND module queue
  \Parameters:
		msg - pointer to the message pulled.
  \Returns:
		XH_OK if succes or other if failed
\*---------------------------------------------------------------------------*/
{
	while((XComSendPushIdx == XComSendPullIdx) && (!XComSendOverload))
	{
		X_NDS_OS_Time_Delay (3 * OneSec);
	}

	memcpy( (void*)msg, (void*)&XComSendMsgQueue[XComSendPullIdx], (int)XComSendMaxMsgSize );
	XComSendPullIdx++;
	XComSendPullIdx = XComSendPullIdx & (XCOM_MSG_QUEUE_SIZE - 1);
	XComSendOverload = XFALSE;

	return X_OK;
}

/*===========================================================================*/
void XCOM_SEND_PrintVer()
{
    XDEBUG_FLD_LOG_1_HARM(NOLOG, DBG_MOD_COMM, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG,"%s", HelloString);
}

