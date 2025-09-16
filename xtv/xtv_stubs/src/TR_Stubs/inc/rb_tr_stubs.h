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
#ifndef _RB_TR_STUBS_H_
#define _RB_TR_STUBS_H_

/*****************************************************************************\
  \Include files
\*****************************************************************************/

/* system include files */
#include <stdio.h>
#include <string.h>
#include "xtvtypes.h"
#include "xdebug_ng.h"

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
#include "rb.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*===========================================================================*/
PUBFUNC XSTATUS RB_TR_STUB_GetHandles(	_in_  XULONG max_num,
	_out_ RB_HANDLE * pRb_handles, _out_ XULONG *pNum_handles);

/*===========================================================================*/
PUBFUNC XSTATUS RB_TR_STUB_GetTotalDiskSize(_in_ RB_HANDLE rbHandle,
	_in_ XULONG *rbDiskSize);

/*===========================================================================*/
PUBFUNC XSTATUS RB_TR_STUB_GetRbDiskLabel(_in_ RB_HANDLE rbHandle,
	_out_ XUCHAR *rbDiskLabel);

#endif /* _RB_TR_STUBS_H_ */



