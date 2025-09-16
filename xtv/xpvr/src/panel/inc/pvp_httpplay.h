/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Purpose: Play module API

  ===========================================================================
  VSS file:    $Workfile: pvp_httpplay.h $    $Revision: 4 $
  VSS last change:    $Author:  $    $Date: 3/30/04 6:27p $    $Modtime: 3/30/04 2:19p $

\*****************************************************************************/

#ifndef _PVPHTTPPLAY_H_
#define _PVPHTTPPLAY_H_


/*****************************************************************************\
  \Include files
\*****************************************************************************/
	
	/*****************************************************************************\
	  \Include files
	\*****************************************************************************/
	/* system include files */
	
	
	/* project include files */
#include "pvp_common.h"
#include "hnsm_api.h"
	
	/*****************************************************************************\
	  \Definitions
	\*****************************************************************************/
	
	
	/*****************************************************************************\
	  \Functions prototypes
	\*****************************************************************************/
	
	/*===========================================================================*/
PUBFUNC XSTATUS PANEL_HttpPlayConfigure (
									 _in_   XCONNID	con_id,
									 _in_  XLOCATOR	*src,
									 _in_  XLOCATOR	*dest,
									 _in_   XULONG session_hdl,
									 _in_  XLONG	speed,
									 _out_ XCONNECTION	*phttpPlay_xcon);

PUBFUNC XSTATUS PANEL_HttpPlayStop (_in_  XCONNECTION	xcon, _in_  XSTOP_MODE   stop_mode,_in_ XULONG 	stop_reason);
void  XHSM_EventListner(HNSMC_SESSION_HANDLE session_handle,
							    HNSMC_EVENT_PAYLOAD *payload);

PUBFUNC void PANEL_HandleInternalHNSM_Session(_in_ XMSG *pMsg);

PUBFUNC void PANEL_HandleInternalHttpPlayEofMsg(_in_ XMSG * pMsg,
                                                                    _in_ XUSHORT con_entry);

PUBFUNC XSTATUS PANEL_HttpPlaySetSpeed (_in_  XCONNECTION	xcon, _in_  XLONG speed);
PUBFUNC void PANEL_HandleInternalHTTPPlaySpeedMsg(_in_ XMSG * pMsg, _in_ XUSHORT con_entry);

#endif /* _PLAY_H_ */
