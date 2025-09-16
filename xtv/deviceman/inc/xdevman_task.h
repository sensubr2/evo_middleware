/*****************************************************************************\
  Copyright (C) 2008  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Purpose: 

  ===========================================================================
  VSS file:    $Workfile: $    $Revision: $
  VSS last change:    $Author: $    $Date: $    $Modtime: $
  
\*****************************************************************************/

#ifndef _XDEVMAN_TASK_H_
#define _XDEVMAN_TASK_H_

/*****************************************************************************\
  \Include files
\*****************************************************************************/

/* system include files */
#include "xporting.h"
#include "xtv1_037.h"

/* project include files */


/*****************************************************************************\
  \Definitions
\*****************************************************************************/
typedef XSTATUS (* XDEVMAN_TASK_MessageHandler)(_in_ XMSG *msg);

typedef struct _XDEVMAN_TASK
{
    XULONG  hTask;
	XBOOL	IsInitiated;
    XBOOL   IsRunning;
	XBOOL	IsTerminated;
	XDEVMAN_TASK_MessageHandler MessageHandler;
} XDEVMAN_TASK;

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/


/*===========================================================================*/
PUBFUNC XSTATUS XDEVMAN_TASK_Init(char *pcTaskName,
								  int nPriority,
								  unsigned long nStackSize,
								  _in_ X_NDS_OS_MAIN_FUNCTION* pMainFunc,
								  _in_out_ XDEVMAN_TASK* pTask);
/*!<
  \Description: 
  \Parameters: 
      \- pcTaskName : 
      \- nPriority : 
      \- nStackSize : 
      \- pMainFunc : 
      \- pTask : 
  \Returns: 
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS XDEVMAN_TASK_Term(XDEVMAN_TASK* pTask);
/*!<
  \Description: 
  \Parameters: 
      \- pTask : 
  \Returns: 
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XBOOL XDEVMAN_TASK_IsReady(XDEVMAN_TASK* pTask);
/*!<
  \Description: 
  \Parameters: 
      \- pTask : 
  \Returns: 
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XBOOL XDEVMAN_TASK_IsRunning(XDEVMAN_TASK* pTask);
/*!<
  \Description: 
  \Parameters: 
      \- pTask : 
  \Returns: 
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC void XDEVMAN_TASK_Run(XDEVMAN_TASK* pTask);
/*!<
  \Description: 
  \Parameters: 
      \- pTask : 
  \Returns: 
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS XDEVMAN_TASK_SendMessage(XDEVMAN_TASK* pTask,
										 _in_ XMSG* msg);
/*!<
  \Description: 
  \Parameters: 
      \- pTask : 
      \- msg : 
  \Returns: 
\*===========================================================================*/


/* Device manager task main procedure prototype
void XDEVMAN_TASK_StartTask( _in_ void* data)
{
    Wait till the message queue is ready
    while (!(XDEVMAN_TASK_IsReady(XDEVMAN_TASK*)))
    {
		X_NDS_OS_Time_Delay (X_NDS_OS_Time_Tick_Per_Sec ()/2);
	}

    Dispatch the messages to the XDEVMAN
    XDEVMAN_TASK_Run(XDEVMAN_TASK*);
}
*/


#endif /*_XDEVMAN_TASK_H_*/

