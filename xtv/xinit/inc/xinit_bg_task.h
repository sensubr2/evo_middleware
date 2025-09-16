/*****************************************************************************\
  Copyright (C) 2004  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Purpose: Middleware API to XTV services - callback functions, etc.

  ===========================================================================
  VSS file:    $Workfile: xinit_bg_task.h $    $Revision: 14 $
  VSS last change:    $Author: Dkharito $    $Date: 1/13/04 7:27p $    $Modtime: 1/13/04 7:20p $

\*****************************************************************************/

#ifndef _XINIT_BG_TASK
#define _XINIT_BG_TASK

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */


/* project include files */
#include "xtvtypes.h"
#include "xtvser_common.h" 
#include "xinit_int.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/


/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*****************************************************************************/
/* NDS core functions */

#ifdef XTVSER_CONFIG_MW_NDS_CORE

/*===========================================================================*/
XSTATUS XinitBgServicesInit(void);
/*!<
  \Description: Create xinit background task, for all xinit's activities that can run in a lower
  priority task.
  \Parameters:
  \Returns:
\*===========================================================================*/


/*===========================================================================*/
XSTATUS XInitChangeToBgContext (XTV_INIT_MSGS msg_id, XMESSAGE_INFO msg_info);
/*!<
  \Description: Switch the context from some XTV-component's context (that called xinit) to Xinit's task
  (XTV-services task). this will be done by sending a message to the XTV-services task.
    NOTE: In NDSCore the XTV services run in a task that is created by
    project-specific code - so the message is sent by the code that created the task
  \Parameters:
      \- msg_id : describes the event that should be handled after the context-switch.
	  \- msg_info: additional data on the event (to be sent with the message).
  \Returns:
\*===========================================================================*/
#endif /* XTVSER_CONFIG_MW_NDS_CORE */

#endif /*_XMWINIT*/
