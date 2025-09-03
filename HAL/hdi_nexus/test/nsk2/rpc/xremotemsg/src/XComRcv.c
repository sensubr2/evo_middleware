


/*****************************************************************************\
  \Include files
\*****************************************************************************/
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include "XtvTypes.h"
#include "porting.h"
#include "XCom.h"
#include "XComSend.h"
#include "XComRcv.h"
#include "NDSComGlue.h"
#include "priorities.h"
#include <time.h>

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
#define FILE_NAME	   		"$Workfile: XComRcv.c $"
#define FILE_REVISION  		"$Revision: 3 $"
#define FILE_DATE			"$Date: 9/20/04 12:02p $"

/*****************************************************************************\
  \Constants
\*****************************************************************************/
static const char *HelloString		= FILE_DATE" "FILE_REVISION" "FILE_NAME;


/*****************************************************************************\
  \Global Variables
\*****************************************************************************/
static XULONG		XComReceiveHandle;
static XULONG		OneSec;
static XUCHAR		XComReceiveMsgQueue[XCOM_MSG_QUEUE_SIZE][XCOM_MAX_MSG_SIZE];
static XULONG		XComReceivePushIdx;
static XULONG		XComReceivePullIdx;
static XBOOL		XComReceiveOverload;
static XULONG		XComReceiveMaxMsgSize;
static XBOOL   		XComReceiveInitialized;


/*****************************************************************************\
  \Local Functions prototypes
\*****************************************************************************/
static XSTATUS XComReceiveTask		( void );

static XSTATUS XComReceivePushMsg	( XUCHAR *msg );

static XSTATUS XComReceivePullMsg	( XUCHAR *msg );


/*****************************************************************************\
  \Public Function bodies
\*****************************************************************************/

/*===========================================================================*/
XSTATUS XCOM_RCV_Init(XULONG msgSize)
{
	int prtStat;

    XCOMDBG(("XCOM_RCV_Init(msgSize=%d).", msgSize));
	if (XComReceiveInitialized)
	{
        XCOMDBG(("HARM_RCV_Init: Already initialized!!!\n\r"));
		return X_ERROR;
	}

	OneSec = NDS_OS_Time_Tick_Per_Sec();
    XCOMDBG(("HARM_RCV_Init: Creating \"XComReceive\" Process."));

	XComReceiveMaxMsgSize 	= msgSize;

	/* Create the receive process */
	prtStat = NDS_OS_CreateProcess("XComReceive",
                                    (NDS_OS_MAIN_FUNCTION*)XComReceiveTask,
									9,
									XCOM_TASK_STACK_SIZE,
									XCOM_TASK_QUEUE_SIZE,
									sizeof(unsigned long),
									&XComReceiveHandle);
	if(prtStat != NDS_OS_STATUS_OK)
	{
        XCOMDBG(("HARM_RCV_Init: Creation of ""XComReceive"" Process failed!!!\n\r"));
		return X_ERROR;
	}

	XComReceiveInitialized = XTRUE;

	return X_OK;
}

/*===========================================================================*/
XSTATUS XCOM_RCV_Message( XUCHAR *msg )
{
	int	  		prtStat;
	XSTATUS 	status;
	XULONG		internalMsg;

	/* We wait for a message from the receive task saying a message is availible */

	prtStat = NDS_OS_Get_Message( XComReceiveHandle, &internalMsg );

	if(prtStat != NDS_OS_STATUS_OK)
	{
        XCOMDBG(("HARM_RCV_Message: NDS_OS_Get_Message failed!  status[%d]", prtStat));
		return X_ERROR;
	}

	/* Once we know a message is availible we pull it from the receive queue */

	status = XComReceivePullMsg( msg );

	if(status != X_OK)
	{
        XCOMDBG(("HARM_RCV_Message: XComReceivePullMsg failed!  status[%d]", status));
		return X_ERROR;
	}

	return X_OK;
}

/*****************************************************************************\
  \Local Function bodies
\*****************************************************************************/

/*---------------------------------------------------------------------------*/
static XSTATUS XComReceiveTask(void)
/*!<
  \Description: main communication RCV module task
  \Parameters:
		None.
  \Returns:
		XH_OK if succes or other if failed
\*---------------------------------------------------------------------------*/
{
	int	  		prtStat;
	XULONG		internalMsg = 0;
	XSTATUS 	status;
	XUCHAR		comMsg[XCOM_MAX_MSG_SIZE];

	XCOM_WaitFireUp();
    XCOMDBG(("XComReceiveTask() - Fired Up."));

	while(1)
	{
		/* Each receive iteration starts from receivng a com message */

		status = NDSCOM_ReceiveMsg( comMsg );
		if(status != X_OK)
		{
            XCOMDBG(("XComReceiveTask: NDSCOM_ReceiveMsg failed!  status[%d]", status));
			return X_ERROR;
		}

		/* push it to the receive queue */
		status = XComReceivePushMsg( comMsg );
		if(status != X_OK)
		{
            XCOMDBG(("XComReceiveTask: XComReceivePushMsg failed!  status[%d]", status));
			return X_ERROR;
		}

		/* and notify the receive module a message is availible in the queue */
        prtStat = NDS_OS_Send_Message( XComReceiveHandle, internalMsg );
		if(prtStat != NDS_OS_STATUS_OK)
		{
            XCOMDBG(("XComReceiveTask: NDS_OS_Send_Message failed!  status[%d]", prtStat));
			continue;
		}
	}
}

/*---------------------------------------------------------------------------*/
static XSTATUS XComReceivePushMsg( XUCHAR *msg )
/*!<
  \Description: Push a message in the communication RCV module queue
  \Parameters:
		msg - pointer to the message to push.
  \Returns:
		XH_OK if succes or other if failed
\*---------------------------------------------------------------------------*/
{
	while((XComReceivePushIdx == XComReceivePullIdx) && XComReceiveOverload)
	{
		NDS_OS_Time_Delay (3 * OneSec);
	}

	memcpy( (void*)&XComReceiveMsgQueue[XComReceivePushIdx], (void*)msg, (int)XComReceiveMaxMsgSize );
	XComReceivePushIdx++;
	XComReceivePushIdx 	= XComReceivePushIdx & (XCOM_MSG_QUEUE_SIZE - 1);
	XComReceiveOverload	= XTRUE;

	return X_OK;
}

/*---------------------------------------------------------------------------*/
static XSTATUS XComReceivePullMsg( XUCHAR *msg )
/*!<
  \Description: Pull a message from the communication RCV module queue
  \Parameters:
		msg - pointer to the message pulled.
  \Returns:
		XH_OK if succes or other if failed
\*---------------------------------------------------------------------------*/
{
	while((XComReceivePushIdx == XComReceivePullIdx) && (!XComReceiveOverload))
	{
		NDS_OS_Time_Delay (3 * OneSec);
	}


	memcpy( (void*)msg, (void*)&XComReceiveMsgQueue[XComReceivePullIdx], (int)XComReceiveMaxMsgSize );
	XComReceivePullIdx++;
	XComReceivePullIdx = XComReceivePullIdx & (XCOM_MSG_QUEUE_SIZE - 1);
	XComReceiveOverload = XFALSE;

	return X_OK;
}


/*===========================================================================*/
void XCOM_RVC_PrintVer()
{
    XCOMDBG(("%s", HelloString));
}
