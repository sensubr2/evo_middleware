/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Purpose: component common definitions

  ===========================================================================
  VSS file:    $Workfile: DeviceMan_common.h $    $Revision: 3 $
  VSS last change:    $Author: Dkharito $    $Date: 1/07/04 9:57p $    $Modtime: 1/07/04 8:28p $
  
\*****************************************************************************/

#ifndef _DEVICEMAN_TASK_H_
#define _DEVICEMAN_TASK_H_


/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */


/* project include files */



/*****************************************************************************\
  \Definitions
\*****************************************************************************/

typedef struct _DEVICEMANTASK
{
    XULONG  task_handle;
    XBOOL   task_is_running;
} DEVICEMANTASK;

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
PUBFUNC XSTATUS DEVICEMANTASK_Init(_in_out_ DEVICEMANTASK *this);
PUBFUNC XSTATUS DEVICEMANTASK_Shut(_in_out_ DEVICEMANTASK *this);
PUBFUNC XSTATUS DEVICEMANTASK_SendMessage(_in_out_ DEVICEMANTASK *this, _in_ XMSG* msg);
PUBFUNC XSTATUS DEVICEMANTASK_IsReady(_in_ DEVICEMANTASK *this);

#endif /* _DEVICEMAN_TASK_H_ */
