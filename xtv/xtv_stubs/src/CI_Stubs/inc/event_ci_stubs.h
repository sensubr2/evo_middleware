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
*  File Name           : stubs_def.h
*  Author              : Aharon Mazor 
*  Originated          : 2/13/2007 9:21:08 AM
*  
*  Description         : Stubs definitions
*                      : 
*                      : 
*  
******************************************************************************
\*****************************************************************************/
#ifndef _EVENT_CI_STUBS_H_
#define _EVENT_CI_STUBS_H_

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

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

PUBFUNC XBOOL EVENT_COMMON_IMPL_IsRecording (XCATHANDLE cat_handle _in_,
	XPROGHANDLE prog_handle _in_);

PUBFUNC XBOOL EVENT_COMMON_IMPL_IsRecorded  (XCATHANDLE cat_handle _in_,
	XPROGHANDLE prog_handle _in_);

PUBFUNC XBOOL EVENT_COMMON_IMPL_InPlayingState (XCATHANDLE cat_handle _in_, XPROGHANDLE prog_handle _in_);

#endif /* _EVENT_CI_STUBS_H_ */



