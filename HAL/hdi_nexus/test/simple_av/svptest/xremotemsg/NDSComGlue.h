/***************************************************************************
 *     Copyright (c) 2005-2009, Broadcom Corporation
 *     All Rights Reserved
 *     Confidential Property of Broadcom Corporation
 *
 *  THIS SOFTWARE MAY ONLY BE USED SUBJECT TO AN EXECUTED SOFTWARE LICENSE
 *  AGREEMENT  BETWEEN THE USER AND BROADCOM.  YOU HAVE NO RIGHT TO USE OR
 *  EXPLOIT THIS MATERIAL EXCEPT SUBJECT TO THE TERMS OF SUCH AN AGREEMENT.
 *
 * $brcm_Workfile: NDSComGlue.h $
 * $brcm_Revision: M3_NDS_HDI4/2 $
 * $brcm_Date: 6/16/09 9:03a $
 *
 * Module Description: This file was obtained from NDS.
 * 
 * Copyright (C) 2003  : NDS Ltd.
 *
 * P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 * The copyright of this document is vested in NDS Ltd. without whose prior
 * written permission its contents must not be published,adapted
 * or reproduced in any form or disclosed or issued to any third party.
 *
 * ===========================================================================
 * 	This file is the communication porting layer header header, which is
 *	implemented by the platform vendor.
 *
 *	Created by Shlomi Rosenberg Oct 2003
 *
 * Revision History:
 *
 * $brcm_Log: /HDI/Hdi_4/test/simple_av/svptest/xremotemsg/NDSComGlue.h $
 * 
 * M3_NDS_HDI4/2   6/16/09 9:03a agadre
 * CSP237016: Update the NDS server side components to the latest version
 * M.
 *
 *
 ***************************************************************************/

#ifndef _NDS_COM_GLUE_H_
#define _NDS_COM_GLUE_H_

#ifdef __cplusplus
extern "C"{
#endif /* __cplusplus */


/*****************************************************************************\
  \Definitions
\*****************************************************************************/
#ifndef _HARM_COM_H_
#define HARM_MSG_DATA_LEN 	256U
#endif


/*****************************************************************************\
  \Public function prototypes
\*****************************************************************************/

/*===========================================================================*/
#ifdef SOCKET_GLUE_CLIENT
XSTATUS NDSCOM_Init			( char* server_ip );
#else
XSTATUS NDSCOM_Init			( void );
#endif
/*!<
	\Description:
		Initializes the communication port

  	\Parameters:
		None.

	\Returns:
 		XH_OK if ok, other if error
\*===========================================================================*/

/*===========================================================================*/
XSTATUS NDSCOM_SendMsg		( XUCHAR *comMsg );
/*!<
	\Description:
		Sends a message of length HARM_MSG_DATA_LEN via the communication port

  	\Parameters:
		comMsg - pointer to the buffer with the message.

	\Returns:
 		XH_OK if ok, other if error
\*===========================================================================*/

/*===========================================================================*/
XSTATUS NDSCOM_ReceiveMsg	( XUCHAR *comMsg );
/*!<
	\Description:
		Receives a message of length HARM_MSG_DATA_LEN via the communication port

  	\Parameters:
		comMsg - pointer to the buffer with the message.

	\Returns:
 		XH_OK if ok, other if error
\*===========================================================================*/


#endif
