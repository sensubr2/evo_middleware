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

#ifndef _PVPLIVEHTTP_H_
#define _PVPLIVEHTTP_H_


/*****************************************************************************\
  \Include files
\*****************************************************************************/
	
	/*****************************************************************************\
	  \Include files
	\*****************************************************************************/
	/* system include files */
	
	
	/* project include files */
#include "pvp_common.h"
	
	/*****************************************************************************\
	  \Definitions
	\*****************************************************************************/
	
	
	/*****************************************************************************\
	  \Functions prototypes
	\*****************************************************************************/
	
	/*===========================================================================*/
PUBFUNC XSTATUS PANEL_LiveHttpConfigure (
									 _in_  XCONNID	con_id,
									 _in_  XLOCATOR	*src,
									 _in_  XLOCATOR	*dest,
									 _in_ XULONG tuner_id,
									 _out_ XCONNECTION	*pliveHttp_xcon);

PUBFUNC XSTATUS PANEL_LiveHttpStop (_in_  XCONNECTION	xcon, _in_  XSTOP_MODE   stop_mode,_in_ XULONG 	stop_reason);




#endif /* _PLAY_H_ */
























