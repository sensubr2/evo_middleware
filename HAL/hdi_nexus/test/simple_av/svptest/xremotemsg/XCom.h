/***************************************************************************
 *     Copyright (c) 2005-2009, Broadcom Corporation
 *     All Rights Reserved
 *     Confidential Property of Broadcom Corporation
 *
 *  THIS SOFTWARE MAY ONLY BE USED SUBJECT TO AN EXECUTED SOFTWARE LICENSE
 *  AGREEMENT  BETWEEN THE USER AND BROADCOM.  YOU HAVE NO RIGHT TO USE OR
 *  EXPLOIT THIS MATERIAL EXCEPT SUBJECT TO THE TERMS OF SUCH AN AGREEMENT.
 *
 * $brcm_Workfile: XCom.h $
 * $brcm_Revision: M3_NDS_HDI4/2 $
 * $brcm_Date: 6/16/09 9:08a $
 *
 * Module Description: This file was obtained from NDS.
 * 
 *   Copyright (C) 2003  : NDS Ltd.
 *
 * P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 * The copyright of this document is vested in NDS Ltd. without whose prior
 * written permission its contents must not be published,adapted
 * or reproduced in any form or disclosed or issued to any third party.
 *
 * ===========================================================================
 * 	This file is the communication module header.
 *
 *
 * Revision History:
 *
 * $brcm_Log: /HDI/Hdi_4/test/simple_av/svptest/xremotemsg/XCom.h $
 * 
 * M3_NDS_HDI4/2   6/16/09 9:08a agadre
 * CSP237016: Update the NDS server side components to the latest version
 * M.
 *
 *
 ***************************************************************************/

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
#define XCOMDBG(x) printf##x	
#else
/* changed from XTV_Harm_trace to printf by peter to be used outside of harmonizer */
#ifdef __LINUX__
#define XCOMDBG(x) /*printf x*/ /* DB printf##x */
#else
#define XCOMDBG(x) printf##x
#endif
#endif

#define XCOM_MSG_QUEUE_SIZE		0x40U
#define XCOM_TASK_STACK_SIZE	0x1800
#define	XCOM_TASK_QUEUE_SIZE    0x40U
#define	XCOM_MAX_MSG_SIZE	    400U


/*****************************************************************************\
  \Public function prototypes
\*****************************************************************************/

/*===========================================================================*/
#ifdef SOCKET_GLUE_CLIENT
XSTATUS 	XCOM_Init		(XULONG msgSize, char* server_ip);
#else
XSTATUS 	XCOM_Init		(XULONG msgSize);
#endif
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
