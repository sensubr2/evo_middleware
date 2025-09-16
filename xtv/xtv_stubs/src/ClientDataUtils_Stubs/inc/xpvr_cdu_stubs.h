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
*  File Name           : xpvr_cdu_stubs.h
*  Author              : Dafna Kidron 
*  Originated          : 4/14/2010 1:59:08 PM
*  
*  Description         : Simulation of some XPVR's functions - based on the simulation developed in RCM for labrat-testing.
*                      : 
*                      : 
*  
******************************************************************************
\*****************************************************************************/
#ifndef _XPVR_CDU_STUBS_H_
#define _XPVR_CDU_STUBS_H_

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

PUBFUNC XSTATUS XPVR_CDU_STUB_GetDestinationClients(	_in_ XLOCATOR * pDest,
													_out_ int * pNum_xclients,
													_out_ XCLIENT_ID * pXclient_id);


PUBFUNC XSTATUS XPVR_CDU_STUB_GetClientDestinations(	_in_ XCLIENT_ID xclient_id,
													_out_ int       * pNum_dest,
													_out_ XLOCATOR  * pDest);

#endif /* _XPVR_CDU_STUBS_H_ */



