/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  	This header file is the communication control file that contains 
	definitions in the HOST and TARGET for special messages. These
	messages will be parsered in the Communication layer and will not
	be sent to the "message parser" task. They contain specail messages
	such as abort running long time task such as File-System Automation.

 	Created by Yoram Sabban Jun 2006
  ===========================================================================
  VSS file:    $Workfile: xcomctrl.h $    $Revision: 1 $
  VSS last change:    $Author: Ysabban $    $Date: 6/21/05 10:06a $    $Modtime: 6/08/05 1:29p $

\*****************************************************************************/
#ifndef _XCOMCTRL_H_
#define _XCOMCTRL_H_

#ifdef __cplusplus
extern "C"{
#endif /* __cplusplus */


/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/* 
   Control messages for the Harmonizer app_id that sent from 
   the HOST to the TARGET.
*/
#define HARM_MSG_CONTROL          9999  /* A special message ro the Target. */

/* Definitions of the message types in the Control messages. */
#define HARM_STOP_FS_AUTOMATION   100


/* 
   Information messages for the Harmonizer app_id that sent from 
   the TARGET to the HOST.
*/
#define HARM_IRD_MSG_FOR_FS_AUTO   500

#ifdef __cplusplus
}
#endif /* __cplusplus */

#endif
