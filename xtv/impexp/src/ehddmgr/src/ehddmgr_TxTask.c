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

/* project include files */
#include "ehddmgr_task.h"
#include "ehddmgr_int.h"
/*****************************************************************************\
  \Definitions
\*****************************************************************************/
#define ILLEGAL_TASK_HANDLE 0 

/*****************************************************************************\
  \Constants
\*****************************************************************************/
#define eHDDMGR_TASK_MSG_SIZE            sizeof(XMSG)

/*****************************************************************************\
  \Variables
\*****************************************************************************/

XDEBUG_DEFINE_FILE(__FILE__, IMPEXP_eHDDMGR);

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/


/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*===========================================================================*/
//////////////////eHDDMGR_TASK class//begin////////////////////////////////////
/*===========================================================================*/
XSTATUS eHDDMGR_TASK_Init(char *pcTaskName,
						  int nPriority,
						  unsigned long nStackSize,
						  X_NDS_OS_MAIN_FUNCTION* pMainFunc,
						  eHDDMGR_TASK* pTask)
{
	XDEBUG_DEFINE_FUNC(eHDDMGR_TASK_Init)

	int     task_state = X_NDS_OS_STATUS_OK;

	XDEBUG_LOW_REPORT_0(0u, "init started");

	if((pMainFunc == XNULL) ||(pTask == XNULL))
	{
		return XSTATUS_INVALID_PARAMS;
	}

	if ( !pTask->IsInitiated )
	{
		pTask->IsInitiated = XTRUE;

		/* Init the task's variables */
		pTask->hTask     = ILLEGAL_TASK_HANDLE;
		pTask->IsRunning = XFALSE;
		pTask->IsTerminated = XFALSE;

		XDEBUG_EXTBEFORE_5(0u, "X_NDS_OS_CreateProcess, process name = %s, Task priority = %d, \
		Stack size = %d, Max messages in queue = %d, Message size = %d",
		pcTaskName, nPriority, nStackSize, eHDDMGR_TASK_MAX_MSGS_IN_QUEUE, 
		eHDDMGR_TASK_MSG_SIZE);
		task_state = X_NDS_OS_CreateProcess(pcTaskName, pMainFunc,nPriority, nStackSize,
		eHDDMGR_TASK_MAX_MSGS_IN_QUEUE, 
		eHDDMGR_TASK_MSG_SIZE, &(pTask->hTask));
		XDEBUG_EXTAFTER_2(0u, "X_NDS_OS_CreateProcess, status = %d, task handle = %d", task_state, pTask->hTask);

		if(task_state != X_NDS_OS_STATUS_OK)
		{
			XDEBUG_EXTBEFORE_1(0u, "X_NDS_OS_Time_Delay, delay = %d", X_NDS_OS_Time_Tick_Per_Sec ());
			X_NDS_OS_Time_Delay (X_NDS_OS_Time_Tick_Per_Sec ());
			XDEBUG_EXTAFTER_0(0u, "X_NDS_OS_Time_Delay");

			XDEBUG_ASSERT_ZERO("THE eHDDMGR TASK IS NOT CREATED!!!");

			XDEBUG_EXTBEFORE_1(0u, "X_NDS_OS_Time_Delay, delay = %d", X_NDS_OS_Time_Tick_Per_Sec ());
			X_NDS_OS_Time_Delay (X_NDS_OS_Time_Tick_Per_Sec ());
			XDEBUG_EXTAFTER_0(0u, "X_NDS_OS_Time_Delay");

			return XSTATUS_INIT_FAILURE;
		}
	}

XDEBUG_LOW_REPORT_0(0u, "init finished");
return XSTATUS_OK;
}

/*===========================================================================*/
PUBFUNC XSTATUS eHDDMGR_TASK_Term(eHDDMGR_TASK* pTask)
{
	XDEBUG_DEFINE_FUNC(eHDDMGR_TASK_Term)

	XMSG msg;

	XDEBUG_LOW_REPORT_0(0u, "terminate task");

	if(pTask == XNULL)
	{
		return XSTATUS_INVALID_PARAMS;
	}

	msg.msg_class = E_eHDDMGR_MESSAGE_CLASS_TASK;
	msg.type = E_eHDDMGR_TASK_MESSAGE_TERMINATE;

	eHDDMGR_Tx_SendMessage(&msg);

	return XSTATUS_OK;
}

/*===========================================================================*/
PUBFUNC XBOOL eHDDMGR_TASK_IsRunning(eHDDMGR_TASK* pTask)
{
	XDEBUG_DEFINE_FUNC(eHDDMGR_TASK_IsRunning)

	XDEBUG_HIGH_REPORT_0(0u, " ");

	if(pTask == XNULL)
	{
		return XFALSE;
	}

	return pTask->IsRunning; 
}

/*===========================================================================*/
PUBFUNC XBOOL eHDDMGR_TASK_IsReady(eHDDMGR_TASK* pTask)
{
	XDEBUG_DEFINE_FUNC(eHDDMGR_TASK_IsReady)

	XDEBUG_HIGH_REPORT_0(0u, " ");

	if(pTask == XNULL)
	{
		return XFALSE;
	}

	return (pTask->hTask!=ILLEGAL_TASK_HANDLE)?XTRUE:XFALSE; 
}

/*===========================================================================*/
PUBFUNC void eHDDMGR_TASK_Run(eHDDMGR_TASK* pTask)
{
	XDEBUG_DEFINE_FUNC(eHDDMGR_TASK_Run)

	int os_state=X_NDS_OS_STATUS_OK;
	XSTATUS stat=XSTATUS_OK;
	XMSG    msg;

	if(pTask!=XNULL)
	{
		pTask->IsRunning=XTRUE;
	}

	while((pTask!=XNULL) && (pTask->IsTerminated == XFALSE))
	{
		/* Get a message from the queue */
		os_state = X_NDS_OS_Get_MessageEx(pTask->hTask, (void *)&msg, sizeof(XMSG));
		if(os_state == X_NDS_OS_STATUS_OK)
		{
			if(msg.msg_class == E_eHDDMGR_MESSAGE_CLASS_TASK)
			{
				switch(msg.type)
				{
					case E_eHDDMGR_TASK_MESSAGE_TERMINATE:
					pTask->IsTerminated = XTRUE;
					break;

					case E_eHDDMGR_TASK_MESSAGE_TX_START:
					case E_eHDDMGR_TASK_MESSAGE_TX_STOP:						
			{
						XDEBUG_LOW_REPORT_2(0u, "Class:%d::Type:%d",msg.msg_class,msg.type);
				/* Dispatch the message */
				if(pTask->MessageHandler!=XNULL)
				{
					stat = pTask->MessageHandler(&msg);
					if(stat != XSTATUS_OK)
					{
						XDEBUG_ERROR_2(0u, "MessageHandler. Message processing failed! task_handle=0x%X ,status=%d", pTask->hTask, stat);
					}
				}
				else
				{
					XDEBUG_ERROR_1(0u, "MessageHandler does not exist for the process! task_handle=0x%X", pTask->hTask);
				}
					
					}
					break;
					
					default:
					break;
				}
			}
			else
			{
				XDEBUG_LOW_REPORT_1(0u, "Invalid Class:%d received",msg.msg_class);
			}
		}
		else
		{
			XDEBUG_ERROR_2(0u, "X_NDS_OS_Get_MessageEx is failed! task_handle=0x%X ,status=%d", pTask->hTask, os_state);
		}
	}

	XDEBUG_LOW_REPORT_2(0u, "Task terminated, task handle = 0x%x, status = %d", pTask->hTask, stat);
}

