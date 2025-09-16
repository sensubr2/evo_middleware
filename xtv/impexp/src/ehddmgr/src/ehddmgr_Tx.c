/*****************************************************************************\
  Copyright (C) 2012  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Implementation details: 

  ===========================================================================
  VSS file:    $Workfile: $    $Revision: $
  VSS last change:    $Author: $    $Date: $    $Modtime: $
  
\*****************************************************************************/


/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include "xdebug_ng.h"
#include "x37_common.h"

/* project include files */
#include "ehddmgr_task.h"
#include "ehddmgr_int.h"
/*****************************************************************************\
  \Definitions
\*****************************************************************************/


/*****************************************************************************\
  \Constants
\*****************************************************************************/


/*****************************************************************************\
  \Variables
\*****************************************************************************/


XDEBUG_DEFINE_FILE(__FILE__, IMPEXP_eHDDMGR);
#define X_IS_ERR(s)						((s & 0x8000) != 0)

static eHDDMGR_TASK eHDDMGR_Tx_Task;

PRVFUNC XSTATUS eHDDMGR_Tx_ReceiveMessage( XMSG *msg)
{
	XDEBUG_DEFINE_FUNC(eHDDMGR_Tx_ReceiveMessage)
	XSTATUS status = XSTATUS_OK;

	if (msg==XNULL)
	{
		return XSTATUS_INVALID_PARAMS;
	}

	switch(msg->type)
	{
		case E_eHDDMGR_TASK_MESSAGE_TX_START:
		{
			XCHAR *srcPath,*destPath;

			srcPath = msg->info.vfp[0];
			destPath = msg->info.vfp[1];
			status = eHDDMGR_SAMIF_TransferFile(srcPath,destPath);
		}
		break;

		case E_eHDDMGR_TASK_MESSAGE_TX_STOP:
		break;

		case E_eHDDMGR_TASK_MESSAGE_TX_COMPLETED:
		break;

		default:
			XDEBUG_ERROR_1(0u, "Unknown message type received, type = %d",msg->type);
		break;
	}

	if(status != X_OK)
	{
		XDEBUG_ERROR_1(0u, "Status = %d", status);
	}
	return status;
}

/*===========================================================================*/
PRVFUNC void eHDDMGR_Tx_MainFunc (void* pData)
{
	XDEBUG_DEFINE_FUNC(eHDDMGR_Tx_MainFunc)

	XDEBUG_HIGH_REPORT_0(0u, " ");

	/* Wait till the message queue is ready */
	XDEBUG_HIGH_REPORT_1(0u, "Wait until the eHDDMGR_Tx task is created! task_handle=0x%X ", eHDDMGR_Tx_Task.hTask);
	while (!(eHDDMGR_TASK_IsReady(&eHDDMGR_Tx_Task)))
	{
		X_NDS_OS_Time_Delay (X_NDS_OS_Time_Tick_Per_Sec ()/2);
	}
	XDEBUG_HIGH_REPORT_1(0u, "The eHDDMGR_Tx task is runnning:)! task_handle=0x%X ", eHDDMGR_Tx_Task.hTask);

	/*Dispatch the messages to the XDEVMAN*/
	eHDDMGR_TASK_Run(&eHDDMGR_Tx_Task);
}

/*===========================================================================*/
PUBFUNC XSTATUS eHDDMGR_Tx_Init(void)
{
	XDEBUG_DEFINE_FUNC(eHDDMGR_Tx_Init)
	XSTATUS status = XSTATUS_OK;
	XDEBUG_HIGH_REPORT_0(0u, "initialization started!");

	if(status == X_OK)
	{
		eHDDMGR_Tx_Task.IsInitiated = XFALSE;
		eHDDMGR_Tx_Task.MessageHandler = eHDDMGR_Tx_ReceiveMessage;
		status = eHDDMGR_TASK_Init(
		eHDDMGR_Tx_TASK_NAME, 
		eHDDMGR_Tx_TASK_PRIORITY,
		eHDDMGR_Tx_TASK_STACK_SIZE, 
		eHDDMGR_Tx_MainFunc, 
		&eHDDMGR_Tx_Task);
	}

	if(status == X_OK)
	{
		while(!eHDDMGR_TASK_IsRunning(&eHDDMGR_Tx_Task))
		{
			XDEBUG_EXTBEFORE_1(0u, "X_NDS_OS_Time_Delay, delay = %d", X_NDS_OS_Time_Tick_Per_Sec ()/2);
			X_NDS_OS_Time_Delay (X_NDS_OS_Time_Tick_Per_Sec ()/2);
			XDEBUG_EXTAFTER_0(0u, "X_NDS_OS_Time_Delay");
		}
	}

	XDEBUG_HIGH_REPORT_1(0u, "initialization finished, status = %d!", status);
	XDEBUG_ASSERT(!X_IS_ERR(status));
	return status;
}

/*===========================================================================*/
PUBFUNC	void eHDDMGR_Tx_RegisterCallback ( eHDDMGR_FILE_TX_CB txCbFunc, XUSHORT txCbData )
{
	XDEBUG_DEFINE_FUNC(eHDDMGR_Tx_RegisterCallback);

	eHDDMGR_SAMIF_RegisterNotifyFn ( txCbFunc,txCbData);
}

/*===========================================================================*/
PUBFUNC XSTATUS eHDDMGR_Tx_SendMessage(_in_ XMSG* msg)
{
	XDEBUG_DEFINE_FUNC(eHDDMGR_Tx_SendMessage)

	if(eHDDMGR_TASK_IsRunning(&eHDDMGR_Tx_Task))
	{
		return X_NDS_OS_Send_MessageEx(eHDDMGR_Tx_Task.hTask, msg, sizeof(XMSG));
	}
	else
	{
		XDEBUG_ERROR_0(0u, "The eHDDMGR_Tx task is not runnning, send message failed!");

		return XSTATUS_NOT_RUNNING;
	}
}

/*===========================================================================*/
PUBFUNC XSTATUS eHDDMGR_Tx_TriggerTransfer ( XMSG *msg, XBOOL bIsStart )
{
	XDEBUG_DEFINE_FUNC(eHDDMGR_StartTransfer)
	XSTATUS retStat = XSTATUS_OK;	

	retStat = eHDDMGR_SAMIF_TerminateTransfer ( bIsStart ? XFALSE : XTRUE );
	XERR_OK_GO(retStat);
	retStat = eHDDMGR_Tx_SendMessage ( msg );
			
	XDEBUG_EXIT_POINT;
	return retStat;
}

