/*****************************************************************************
*  Copyright (c) 2005  : NDS - News Digital Systems
*  
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*  
*  The copyright of this document is vested in News Digital Systems Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*  
*  Project Name        : 
*  Task/Module Name    : 
*  File Name           : xclient_cdu_stubs.h
*  Author              : Dafna Kidron 
*  Originated          : 4/14/2010 1:59:08 PM
*  
*  Description         : Simulation of some XClient's functions - based on the simulation developed in RCM for labrat-testing.
*                      : 
*                      : 
*  
******************************************************************************
\*****************************************************************************/
#ifndef _XCLIENT_CDU_STUBS_H_
#define _XCLIENT_CDU_STUBS_H_

/*****************************************************************************\
  \Include files
\*****************************************************************************/

/* system include files */
#include <stdio.h>
#include <string.h>
#include "xtvtypes.h"

/* project include files */
#include "xtv_stubs.h"
#include "xtvser_common.h"
#include "x37_ctlg.h"
#include "xinfo.h"
#include "meta_def.h"
#include "stubs_def.h"
#include "pscca.h"
#include "xtvfsapi.h"
#include "ctlg.h"
#include "event.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

#define MAX_MY_CLIENTS (4) 

typedef struct _MY_XCLIENT {
	XUCHAR		name[20];
	XCLIENT_ID  id;
	int			dest;
} MY_XCLIENT;

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

PUBFUNC XSTATUS XCLIENT_CDU_STUB_Add(_in_ XUCHAR * client_name,
									_out_ XCLIENT_ID *pClient_id);


PUBFUNC XSTATUS XCLIENT_CDU_STUB_SendNotification(
	     		_in_ XCLIENT_ID from_client_id,
	     		_in_ XCLIENT_ID to_client_id,
				_in_ XUSHORT event,
				_in_ XULONG identifier,
				_in_ XULONG result,
				_in_ XCLIENT_NOTIFY_FILTER_DATA* pNotify_filter_data);


#endif /* _XCLIENT_CDU_STUBS_H_ */



