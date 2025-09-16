/*****************************************************************************\
  Copyright (C) 2012  : NDS Ltd.
  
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

#ifndef _eHDDMGR_TASK_H_
#define _eHDDMGR_TASK_H_

/*****************************************************************************\
  \Include files
\*****************************************************************************/

/* system include files */
#include "xporting.h"
#include "xtvser_common.h"
#include "xtv1_037.h"

/* project include files */

#define eHDDMGR_Tx_TASK_NAME 			"eHDDTXTASK"
#define eHDDMGR_TASK_MAX_MSGS_IN_QUEUE   32
#define eHDDMGR_Tx_TASK_PRIORITY		X_NDS_OS_PRIORITY_95
#define eHDDMGR_Tx_TASK_STACK_SIZE 		(8192)
#define eHDDMGR_Tx_TASK_MSG_SIZE        sizeof(XMSG)

typedef enum _eHDDMGR_TASK_MESSAGE
{
	E_eHDDMGR_TASK_MESSAGE_NONE,
	E_eHDDMGR_TASK_MESSAGE_TX_PREPARE,		
	E_eHDDMGR_TASK_MESSAGE_TX_START,
	E_eHDDMGR_TASK_MESSAGE_TX_STOP,
	E_eHDDMGR_TASK_MESSAGE_TX_ABRUPTED,	
	E_eHDDMGR_TASK_MESSAGE_TX_COMPLETED,
	E_eHDDMGR_TASK_MESSAGE_TERMINATE,
	E_eHDDMGR_TASK_MESSAGE_LAST
} eHDDMGR_TASK_MESSAGE;

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
typedef XSTATUS (* eHDDMGR_TASK_MessageHandler)(_in_ XMSG *msg);

typedef struct _eHDDMGR_TASK
{
    XULONG  hTask;
	XBOOL	IsInitiated;
    XBOOL   IsRunning;
	XBOOL	IsTerminated;
	eHDDMGR_TASK_MessageHandler MessageHandler;
} eHDDMGR_TASK;

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/


/*===========================================================================*/
PUBFUNC XSTATUS eHDDMGR_TASK_Init(char *pcTaskName,
								  int nPriority,
								  unsigned long nStackSize,
								  _in_ X_NDS_OS_MAIN_FUNCTION* pMainFunc,
								  _in_out_ eHDDMGR_TASK* pTask);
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
PUBFUNC XSTATUS eHDDMGR_TASK_Term(eHDDMGR_TASK* pTask);
/*!<
  \Description: 
  \Parameters: 
      \- pTask : 
  \Returns: 
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XBOOL eHDDMGR_TASK_IsReady(eHDDMGR_TASK* pTask);
/*!<
  \Description: 
  \Parameters: 
      \- pTask : 
  \Returns: 
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XBOOL eHDDMGR_TASK_IsRunning(eHDDMGR_TASK* pTask);
/*!<
  \Description: 
  \Parameters: 
      \- pTask : 
  \Returns: 
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC void eHDDMGR_TASK_Run(eHDDMGR_TASK* pTask);
/*!<
  \Description: 
  \Parameters: 
      \- pTask : 
  \Returns: 
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS eHDDMGR_TASK_SendMessage(eHDDMGR_TASK* pTask,
										 _in_ XMSG* msg);
/*!<
  \Description: 
  \Parameters: 
      \- pTask : 
      \- msg : 
  \Returns: 
\*===========================================================================*/
#endif /*_eHDDMGR_TASK_H_*/

