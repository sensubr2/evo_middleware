/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  	This file is the communication send module header.

 	Created by Shlomi Rosenberg Oct 2003
  ===========================================================================
  VSS file:    $Workfile: xcomsend.h $    $Revision: 1 $
  VSS last change:    $Author: Ysabban $    $Date: 6/21/05 10:06a $    $Modtime: 2/08/05 11:21a $

\*****************************************************************************/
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
