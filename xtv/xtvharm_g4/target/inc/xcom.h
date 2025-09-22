/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  	This file is the communication module header.

 	Created by Shlomi Rosenberg Oct 2003
  ===========================================================================
  VSS file:    $Workfile: xcom.h $    $Revision: 1 $
  VSS last change:    $Author: Ysabban $    $Date: 6/21/05 10:06a $    $Modtime: 6/08/05 1:43p $

\*****************************************************************************/
#ifndef _XCOM_H_
#define _XCOM_H_

#ifdef __cplusplus
extern "C"{
#endif /* __cplusplus */

#define XCOM_REVISION "v1.01"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
#ifdef WIN32
#define XCOMDBG(x) printf x	
#else
#define XCOMDBG(x) XTV_Harm_trace x
#endif

#define XCOM_MSG_QUEUE_SIZE		0x40U
#define XCOM_TASK_STACK_SIZE	0x1800
#define	XCOM_TASK_QUEUE_SIZE    0x40U
#define	XCOM_MAX_MSG_SIZE	    400U


/*****************************************************************************\
  \Public function prototypes
\*****************************************************************************/

/*===========================================================================*/
XSTATUS 	XCOM_Init		(XULONG msgSize);
/*!<
	\Description:
  		Initializing the communication module.

  	\Parameters:
		None.

	\Returns:
 		XH_OK if ok, other if error
\*===========================================================================*/

/*===========================================================================*/
XSTATUS 	XCOM_Run		(void);
/*!<
	\Description:
		Run the communication module.

  	\Parameters:
		None.

	\Returns:
 		XH_OK if ok, other if error
\*===========================================================================*/

/*===========================================================================*/
XSTATUS 	XCOM_Send		(XUCHAR *msg);
/*!<
	\Description:
  		Send a com message.

  	\Parameters:
		msg: pointer to the message to be sent.

	\Returns:
 		XH_OK if ok, other if error
\*===========================================================================*/

/*===========================================================================*/
XSTATUS 	XCOM_Receive	(XUCHAR *msg);
/*!<
	\Description:
  		Receive a com message.

  	\Parameters:
		msg: pointer to the message received.

	\Returns:
 		XH_OK if ok, other if error
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XCOM_WaitFireUp(void);
/*!<
	\Description:
  		waiting for the Semaphore at Send and Receive process creation
 		For use only by the SEND and RCV modules !!!.

  	\Parameters:
		None.

	\Returns:
 		XH_OK if ok, other if error
\*===========================================================================*/

/*===========================================================================*/
void XCOM_PrintVer(void);
/*===========================================================================*/


#ifdef __cplusplus
}
#endif /* __cplusplus */

#endif
