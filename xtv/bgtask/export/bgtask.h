
/*****************************************************************************
*  Copyright (c) 2000  : NDS - News Digital Systems
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in News Digital Systems Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  XTV
*  Task/Module Name    :  BgTask - Background Task
*  File Name           :  bgtask.h
*  Author              :  Michal Kastner
*  Originated          :  31/08/04
*  Description         :  The Background task's interface
******************************************************************************/
#ifndef _BGTASK_H_
#define _BGTASK_H_

#define XSTATUS_ILLEGAL_BGTASK_MSG  (-1)

/* The following are the messages the Background task expects to recieve */
typedef enum _BGBOOK_MSG_CLASS
{
    BGTASK_MSG_CLASS_REMBOOK = 1,
    BGTASK_MSG_CLASS_SERIES,
    BGTASK_MSG_CLASS_XPUSH,
    BGTASK_MSG_CLASS_CRIDRES,
    BGTASK_MSG_CLASS_EVNTLST,
	BGTASK_MSG_CLASS_XUTILS,
    BGTASK_MSG_CLASS_TESTS,
    BGTASK_MSG_CLASS_XARCHIVEMAN,
	BGTASK_MSG_CLASS_MSPP
} BGTASK_MSG_CLASS;

/*typedef XMSG BGBOOK_MSG;*/

/*===========================================================================*/
PUBFUNC XSTATUS BGTASK_Init(void);
/*!<
  \Description: Initializes the BGTASK module
  \Parameters:  None
  \Returns:     XSTATUS_OK if succesfull, an error value otherwise
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS BGTASK_Run(void);
/*!<
  \Description: Runs the BGTASK task
  \Parameters:  None
  \Returns:     XSTATUS_OK if succesfull, an error value otherwise
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS BGTASK_SendMessage(XMSG* p_msg);
/*!<
  \Description: sends a message to the BGTASK task
  \Parameters:
      \- p_msg : a pointer to the message to be sent
  \Returns:     XSTATUS_OK if succesfull, an error value otherwise
\*===========================================================================*/

#endif
