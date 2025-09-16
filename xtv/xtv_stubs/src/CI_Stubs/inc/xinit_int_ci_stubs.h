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
#ifndef _XINIT_INT_CI_STUBS_H_
#define _XINIT_INT_CI_STUBS_H_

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
#include "xinit_int.h"
#include "xporting.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

void XINIT_XTV_COMMON_IMPL_DelayMessages(int delay);

PUBFUNC XSTATUS XINIT_XTV_COMMON_IMPL_Term(void);

PUBFUNC XSTATUS XINIT_XTV_COMMON_IMPL_Init (void);

PUBFUNC XSTATUS XINIT_XTV_COMMON_IMPL_Run (void);

PUBFUNC XSTATUS XTV_COMMON_IMPL_ReceiveMessage (XMSG *msg,XBOOL *b_used);

PUBFUNC XSTATUS XTV_COMMON_IMPL_SendMessage (XMSG *msg);


#endif /* _XINIT_INT_CI_STUBS_H_ */



