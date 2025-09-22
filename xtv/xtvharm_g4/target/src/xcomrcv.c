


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
#include "xcomctrl.h"
#include "harmctrl.h"
#include "harmutil.h"


/*****************************************************************************\
  \Definitions
\*****************************************************************************/
#define FILE_NAME	   		"$Workfile: xcomrcv.c $"
#define FILE_REVISION  		"$Revision: 1 $"
#define FILE_DATE			"$Date: 6/21/05 10:06a $"

#define	_GROUP_ID_          XDEBUG_G_HARM
#define	_FILE_NAME_         "xcpmrcv.c"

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

/* Harmonizer flag variable definitions
*/
static int FS_Auto_Run_flag_STOP = 0;



/*****************************************************************************\
  \Local Functions prototypes
\*****************************************************************************/
static XSTATUS XComReceiveTask		( void );

static XSTATUS XComReceivePushMsg	( XUCHAR *msg );

static XSTATUS XComReceivePullMsg	( XUCHAR *msg );

static void XComMsgCtrl_Parser	( XULONG add1 );


/*****************************************************************************\
  \Public Function bodies
\*****************************************************************************/

/*===========================================================================*/
XSTATUS XCOM_RCV_Init(XULONG msgSize)
{
	int prtStat;

    XDEBUG_FLD_LOG_1_HARM(NOLOG, DBG_MOD_COMM, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG,"XCOM_RCV_Init(msgSize=%d).", msgSize);
	if (XComReceiveInitialized)
	{
                XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_COMM, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG,"HARM_RCV_Init: Already initialized!!!");
		return X_ERROR;
	}

	/* Clear the FS Auto STOP flag. */
	clear_FS_Auto_STOP_flag();

	OneSec = X_NDS_OS_Time_Tick_Per_Sec();
        XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_COMM, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG,"HARM_RCV_Init: Creating \"XComReceive\" Process.");

	XComReceiveMaxMsgSize 	= msgSize;

	/* Create the receive process */
	prtStat = X_NDS_OS_CreateProcess("XComReceive",
                                    (X_NDS_OS_MAIN_FUNCTION*)XComReceiveTask,
									XTVHARMONIZER_PRIORITY_0,
									XCOM_TASK_STACK_SIZE,
									XCOM_TASK_QUEUE_SIZE,
									sizeof(unsigned long),
									&XComReceiveHandle);
	if(prtStat != X_NDS_OS_STATUS_OK)
	{
                XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_COMM, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG,"HARM_RCV_Init: Creation of ""XComReceive"" Process failed!!!");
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
	prtStat = X_NDS_OS_Get_Message( XComReceiveHandle, &internalMsg );
	if(prtStat != X_NDS_OS_STATUS_OK)
	{
                XDEBUG_FLD_LOG_1_HARM(NOLOG, DBG_MOD_COMM, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG,"HARM_RCV_Message: X_NDS_OS_Get_Message failed!  status[%d]", prtStat);
		return X_ERROR;
	}

	/* Once we know a message is availible we pull it from the receive queue */
	status = XComReceivePullMsg( msg );
	if(status != X_OK)
	{
                XDEBUG_FLD_LOG_1_HARM(NOLOG, DBG_MOD_COMM, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG,"HARM_RCV_Message: XComReceivePullMsg failed!  status[%d]", status);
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
    XBOOL           xTRUE = XTRUE;
	int	  		prtStat;
	XULONG		internalMsg = 0;
	XSTATUS 	status;
	XUCHAR		comMsg[XCOM_MAX_MSG_SIZE];
	XULONG		app_id, length, add1;

	XCOM_WaitFireUp();
        XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_COMM, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG,"XComReceiveTask() - Fired Up.");

	while(xTRUE)
	{
		/* Each receive iteration starts from receivng a com message */
		/*while(1)
		{
			X_NDS_OS_Time_Delay (2 * OneSec);
		}*/
		status = NDSCOM_ReceiveMsg( comMsg );
		if(status != X_OK)
		{
                        XDEBUG_FLD_LOG_1_HARM(NOLOG, DBG_MOD_COMM, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG,"XComReceiveTask: NDSCOM_ReceiveMsg failed!  status[%d]", status);
			return X_ERROR;
		}

		/* Check out the app_id field if it is a special Control message. */
		/* In case of a control message, execute the required operation   */
		/* and skip this message.                                         */
		app_id 	= (int)cutol(&comMsg[0], 4);
		if (app_id == HARM_MSG_CONTROL)
		{
			length = (int)cutol(&comMsg[ 4], 4);
			add1   = (int)cutol(&comMsg[ 8], 4);

			/* Check out the Control message received and handle */
			/* the required operation.                           */
			XComMsgCtrl_Parser (add1);
			continue;
		}

		/* push it to the receive queue */
		status = XComReceivePushMsg( comMsg );
		if(status != X_OK)
		{
                        XDEBUG_FLD_LOG_1_HARM(NOLOG, DBG_MOD_COMM, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG,"XComReceiveTask: XComReceivePushMsg failed!  status[%d]", status);
			return X_ERROR;
		}

		/* and notify the receive module a message is availible in the queue */
        prtStat = X_NDS_OS_Send_Message( XComReceiveHandle, internalMsg );
		if(prtStat != X_NDS_OS_STATUS_OK)
		{
                        XDEBUG_FLD_LOG_1_HARM(NOLOG, DBG_MOD_COMM, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG,"XComReceiveTask: X_NDS_OS_Send_Message failed!  status[%d]", prtStat);
			continue;
		}
	}

	/* For Compiler satisfication !!! */
    return X_ERROR;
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
		X_NDS_OS_Time_Delay (3 * OneSec);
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
		X_NDS_OS_Time_Delay (3 * OneSec);
	}

	memcpy( (void*)msg, (void*)&XComReceiveMsgQueue[XComReceivePullIdx], (int)XComReceiveMaxMsgSize );
	XComReceivePullIdx++;
	XComReceivePullIdx = XComReceivePullIdx & (XCOM_MSG_QUEUE_SIZE - 1);
	XComReceiveOverload = XFALSE;

	return X_OK;
}


/*---------------------------------------------------------------------------*/
static void XComMsgCtrl_Parser	( XULONG add1 )
/*!<
  \Description: Check the special Control message received from the HOST.
  \Parameters:
		add1 - The Control message type.
  \Returns: None
\*---------------------------------------------------------------------------*/
{

	switch (add1)
	{
		/* If a FS Auto STOP message is received, set the flag. */
		case HARM_STOP_FS_AUTOMATION:
			FS_Auto_Run_flag_STOP = 1;
			/* Send immediately a ack-message to the Host in order to be synched. */
			SendMsg2PC(1/*FSTesting*/, 0/*len*/, 200/*Sync msg*/, 1/*success*/, NULL);
			break;

		default :
			break;

	} /* End of Switch !!! */
}


/*---------------------------------------------------------------------------*/
XBOOL get_FS_Auto_STOP_flag(void) /* Returns the FS Auto flag status. */
/*!<
  \Description: Return XTRUE, if the FS Auto STOP flag is set , 
				otherwise it returns XFALSE.
  \Parameters: None
  \Returns: 
    - XBOOL : XTRUE if the FS Auto flag is set, XFALSE otherwise.
\*---------------------------------------------------------------------------*/
{
	XBOOL flag;

	if (FS_Auto_Run_flag_STOP == 1)
		flag = XTRUE;
	else
		flag = XFALSE;

	return flag;
}

/*---------------------------------------------------------------------------*/
void clear_FS_Auto_STOP_flag(void) /* Clear the FS Auto flag. */
/*!<
  \Description: Clear the FS Auto STOP flag.
  \Parameters: None
  \Returns: None
\*---------------------------------------------------------------------------*/
{
	FS_Auto_Run_flag_STOP = 0;
}


/*===========================================================================*/
void XCOM_RVC_PrintVer()
{
    XDEBUG_FLD_LOG_1_HARM(NOLOG, DBG_MOD_COMM, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG,"%s", HelloString);
}
