/***************************************************************************
 *     Copyright (c) 2005-2009, Broadcom Corporation
 *     All Rights Reserved
 *     Confidential Property of Broadcom Corporation
 *
 *  THIS SOFTWARE MAY ONLY BE USED SUBJECT TO AN EXECUTED SOFTWARE LICENSE
 *  AGREEMENT  BETWEEN THE USER AND BROADCOM.  YOU HAVE NO RIGHT TO USE OR
 *  EXPLOIT THIS MATERIAL EXCEPT SUBJECT TO THE TERMS OF SUCH AN AGREEMENT.
 *
 * $brcm_Workfile: XComSend.h $
 * $brcm_Revision: M3_NDS_HDI4/2 $
 * $brcm_Date: 6/16/09 9:12a $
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
 * 	This file is the communication send module header.
 *
 *
 * Revision History:
 *
 * $brcm_Log: /HDI/Hdi_4/test/simple_av/svptest/xremotemsg/XComSend.h $
 * 
 * M3_NDS_HDI4/2   6/16/09 9:12a agadre
 * CSP237016: Update the NDS server side components to the latest version
 * M.
 *
 *
 ***************************************************************************/
#ifndef _XCOM_SEND_H_
#define _XCOM_SEND_H_

#ifdef __cplusplus
extern "C"{
#endif /* __cplusplus */


/*****************************************************************************\
  \Public function prototypes
\*****************************************************************************/

/*===========================================================================*/
XSTATUS 	XCOM_SEND_Init		(XULONG msgSize);
/*!<
	\Description:
  		Initializing the communication SEND module.

  	\Parameters:
		None.

	\Returns:
 		XH_OK if ok, other if error
\*===========================================================================*/

/*===========================================================================*/
XSTATUS 	XCOM_SEND_Message	( XUCHAR *msg );
/*!<
	\Description:
  		Send a message via the communication SEND module.

  	\Parameters:
		msg: pointer to the message to be sent.

	\Returns:
 		XH_OK if ok, other if error
\*===========================================================================*/

/*===========================================================================*/
void XCOM_SEND_PrintVer(void);
/*===========================================================================*/

#ifdef __cplusplus
}
#endif /* __cplusplus */

#endif
