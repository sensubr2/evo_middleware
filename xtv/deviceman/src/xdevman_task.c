/*****************************************************************************\
  Copyright (C) 2008  : NDS Ltd.
  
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
#include "deviceman_common.h"
#include "xdevman_task.h"
#include "xdevman_int.h"
/*****************************************************************************\
  \Definitions
\*****************************************************************************/
#define ILLEGAL_TASK_HANDLE 0 

typedef enum _XDEVMAN_TASK_MESSAGE
{
	E_XDEVMAN_TASK_MESSAGE_NONE,
	E_XDEVMAN_TASK_MESSAGE_TERMINATE,
	E_XDEVMAN_TASK_MESSAGE_LAST
}XDEVMAN_TASK_MESSAGE;

/*****************************************************************************\
  \Constants
\*****************************************************************************/
#define XDEVMAN_TASK_MSG_SIZE            sizeof(XMSG)

/*****************************************************************************\
  \Variables
\*****************************************************************************/

XDEBUG_DEFINE_FILE(__FILE__, XDEV)

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/


/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/


/*===========================================================================*/
//////////////////XDEVMAN_TASK class//begin////////////////////////////////////
/*===========================================================================*/
XSTATUS XDEVMAN_TASK_Init(char *pcTaskName,
						  int nPriority,
						  unsigned long nStackSize,
						  X_NDS_OS_MAIN_FUNCTION* pMainFunc,
						  XDEVMAN_TASK* pTask)
{
	XDEBUG_DEFINE_FUNC(XDEVMAN_TASK_Init)

    int     task_state = X_NDS_OS_STATUS_OK;

    XDEBUG_LOW_REPORT_0(0u, "init started");

	if((pMainFunc == XNULL) ||(pTask == XNULL))
	{
		return XDEVMAN_ERR_INVALID_PARAM;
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
							   pcTaskName, nPriority, nStackSize, XDEVMAN_TASK_MAX_MSGS_IN_QUEUE, 
							   XDEVMAN_TASK_MSG_SIZE);
		task_state = X_NDS_OS_CreateProcess(pcTaskName, pMainFunc,nPriority, nStackSize,
			XDEVMAN_TASK_MAX_MSGS_IN_QUEUE, XDEVMAN_TASK_MSG_SIZE, &(pTask->hTask));
		XDEBUG_EXTAFTER_2(0u, "X_NDS_OS_CreateProcess, status = %d, task handle = %d", task_state, pTask->hTask);

        if(task_state != X_NDS_OS_STATUS_OK)
        {
			XDEBUG_EXTBEFORE_1(0u, "X_NDS_OS_Time_Delay, delay = %d", X_NDS_OS_Time_Tick_Per_Sec ());
            X_NDS_OS_Time_Delay (X_NDS_OS_Time_Tick_Per_Sec ());
			XDEBUG_EXTAFTER_0(0u, "X_NDS_OS_Time_Delay");

            XDEBUG_ASSERT_ZERO("THE XDEVMAN TASK IS NOT CREATED!!!");

			XDEBUG_EXTBEFORE_1(0u, "X_NDS_OS_Time_Delay, delay = %d", X_NDS_OS_Time_Tick_Per_Sec ());
            X_NDS_OS_Time_Delay (X_NDS_OS_Time_Tick_Per_Sec ());
			XDEBUG_EXTAFTER_0(0u, "X_NDS_OS_Time_Delay");

            return XDEVMAN_ERR_INIT_FAILURE;
        }
    }
    
    XDEBUG_LOW_REPORT_0(0u, "init finished");
	return X_OK;
}


/*===========================================================================*/
PUBFUNC XSTATUS XDEVMAN_TASK_Term(XDEVMAN_TASK* pTask)
{
	XDEBUG_DEFINE_FUNC(XDEVMAN_TASK_Term)

	XMSG msg;

	XDEBUG_LOW_REPORT_0(0u, "terminate task");

	if(pTask == XNULL)
	{
		return XDEVMAN_ERR_INVALID_PARAM;
	}
	
	msg.msg_class = E_XDEVMAN_MESSAGE_CLASS_TASK;
	msg.type = E_XDEVMAN_TASK_MESSAGE_TERMINATE;

	XDEVMAN_TASK_SendMessage(pTask, &msg);

	return X_OK;
}

/*===========================================================================*/
PUBFUNC XBOOL XDEVMAN_TASK_IsRunning(XDEVMAN_TASK* pTask)
{
    XDEBUG_DEFINE_FUNC(XDEVMAN_TASK_IsRunning)

    XDEBUG_HIGH_REPORT_0(0u, " ");

	if(pTask == XNULL)
	{
		return XFALSE;
	}
    
	return pTask->IsRunning; 
}

/*===========================================================================*/
PUBFUNC XBOOL XDEVMAN_TASK_IsReady(XDEVMAN_TASK* pTask)
{
    XDEBUG_DEFINE_FUNC(XDEVMAN_TASK_IsReady)

    XDEBUG_HIGH_REPORT_0(0u, " ");

	if(pTask == XNULL)
	{
		return XFALSE;
	}
    
	return (pTask->hTask!=ILLEGAL_TASK_HANDLE)?XTRUE:XFALSE; 
}

/*===========================================================================*/
PUBFUNC void XDEVMAN_TASK_Run(XDEVMAN_TASK* pTask)
{
    XDEBUG_DEFINE_FUNC(XDEVMAN_TASK_Run)

    int os_state=X_NDS_OS_STATUS_OK;
	XSTATUS stat=X_OK;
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
			if(msg.msg_class == E_XDEVMAN_MESSAGE_CLASS_TASK)
			{
				switch(msg.type)
				{
				case E_XDEVMAN_TASK_MESSAGE_TERMINATE:
						pTask->IsTerminated = XTRUE;
						break;
				}
			}
			else
			{
				/* Dispatch the message */
				if(pTask->MessageHandler!=XNULL)
				{
					stat = pTask->MessageHandler(&msg);
					if(stat != X_OK)
					{
						XDEBUG_ERROR_2(0u, "MessageHandler. Message processing failed! task_handle=0x%X ,status=%d", pTask->hTask, stat);
					}
				}
				else
				{
					XDEBUG_ERROR_1(0u, "MessageHandler does not exist for the process! task_handle=0x%X", pTask->hTask);
				}
			}
        }
        else
        {
            XDEBUG_ERROR_2(0u, "X_NDS_OS_Get_MessageEx is failed! task_handle=0x%X ,status=%d", pTask->hTask, os_state);
        }
    }

	XDEBUG_LOW_REPORT_2(0u, "Task terminated, task handle = 0x%x, status = %d", pTask->hTask, stat);
}

/*===========================================================================*/
PUBFUNC XSTATUS XDEVMAN_TASK_SendMessage(XDEVMAN_TASK* pTask,
										 _in_ XMSG* msg)
{
	XDEBUG_DEFINE_FUNC(XDEVMAN_TASK_SendMessage)
    int os_state = X_NDS_OS_STATUS_OK;

    XDEBUG_HIGH_REPORT_0(0u, " ");
    if ( XDEVMAN_TASK_IsRunning(pTask) )
    {
        os_state = X_NDS_OS_Send_MessageEx(pTask->hTask, msg, sizeof(XMSG));
        if(os_state != X_NDS_OS_STATUS_OK)
        {
            XDEBUG_ERROR_2(0u, "X_NDS_OS_Send_MessageEx is failed! task_handle=0x%X ,status=%d", pTask->hTask, os_state);
            return XDEVMAN_ERR_SYSTEM_FAILURE;
        }
    }
    else
    {
        XDEBUG_ERROR_1(0u, "X_NDS_OS_Send_MessageEx was no called because the task is not initialized yet! task_handle=0x%X(don't count on the value:))", pTask->hTask);
        return XDEVMAN_ERR_INIT_FAILURE;
    }

    return X_OK;
}

