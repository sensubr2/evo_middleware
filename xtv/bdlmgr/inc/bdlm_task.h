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

#ifndef _BDLM_TASK_H_
#define _BDLM_TASK_H_


/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include "xtvtypes.h"
#include "xtvser_common.h"

/* project include files */



/*****************************************************************************\
  \Definitions
\*****************************************************************************/
#define BDLMTASK_NUMBER_OF_CLIENT 22
#define BDLMTASK_ILLEGAL_CLIENT_HANDLE XNULL //(void*)0xFFFFFFFF
#define BDLMTASK_EXT_INFO_MAX_SIZE  16 /*in bytes- maximum size of extended info*/

typedef struct _BDLM_XMSG
{
	XUSHORT	msg_class;
	XUSHORT	type;
	XMESSAGE_INFO	info;
	XUCHAR ext_info[BDLMTASK_EXT_INFO_MAX_SIZE];
} BDLM_XMSG;

typedef XBOOL (*BDLMTASK_ProcessMessage) ( _in_ BDLM_XMSG  *msg, _in_ void* prv_data);

typedef struct _BDLMTASK_CLIENT
{
    BDLMTASK_ProcessMessage process_message_cb;
    void* prv_data;
}BDLMTASK_CLIENT;

typedef struct _BDLMTASK
{
    XULONG  task_handle;
    XBOOL   task_is_running;
    BDLMTASK_CLIENT clients[BDLMTASK_NUMBER_OF_CLIENT];
    int number_of_clients;
} BDLMTASK;

typedef void* BDLMTASK_CLIENT_HANDLE;


/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
PUBFUNC XSTATUS BDLMTASK_Init(_in_out_ BDLMTASK *this);
PUBFUNC BDLMTASK_CLIENT_HANDLE BDLMTASK_AddClient(_in_out_ BDLMTASK *this,
                                                _in_ BDLMTASK_ProcessMessage cb, 
                                                _in_ void* prv_data);
PUBFUNC void BDLMTASK_RemoveClient(_in_out_ BDLMTASK *this,
                                                    _in_ BDLMTASK_CLIENT_HANDLE handle);
PUBFUNC XSTATUS BDLMTASK_Shut(_in_out_ BDLMTASK *this);
PUBFUNC XSTATUS BDLMTASK_SendMessage(_in_out_ BDLMTASK *this, _in_ BDLMTASK_CLIENT_HANDLE handle, _in_ BDLM_XMSG* msg);
PUBFUNC XBOOL BDLMTASK_IsReady(_in_ BDLMTASK *this);
PUBFUNC XBOOL BDLMTASK_WaitUntilTaskIsReady(_in_ BDLMTASK *this);

#endif /* _BDLM_TASK_H_ */
