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
#ifndef _XSETUP_TR_STUBS_H_
#define _XSETUP_TR_STUBS_H_

#ifdef XTV_STUBS_XSETUP_TR_STUBS_ON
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
#include "xsetup.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*===========================================================================*/
PUBFUNC XSTATUS XSETUP_TR_STUB_GetMinimumRecordingSizeLimit (_out_ XDURATION *pDuration);

/*===========================================================================*/
PUBFUNC XSTATUS XSETUP_TR_STUB_GetMinimumRecordingDiskSize (_out_ XULONG *pSize);

/*===========================================================================*/
PUBFUNC XSTATUS XSETUP_TR_STUB_GetDefaultMaxBitrate (_out_ XULONG *pBitrate);

/*===========================================================================*/
PUBFUNC XSTATUS XSETUP_TR_STUB_GetDefaultAverageBitrate(XULONG *pBitrate);

/*===========================================================================*/
PUBFUNC XSTATUS XSETUP_TR_STUB_GetDiskSizeLimit (XDURATION *pDuration);

#else

#define XSETUP_TR_STUB_GetMinimumRecordingSizeLimit(a)		XSTATUS_ERROR;	XDEBUG_ASSERT_ZERO("not supported")
#define XSETUP_TR_STUB_GetMinimumRecordingDiskSize(a)		XSTATUS_ERROR;	XDEBUG_ASSERT_ZERO("not supported")
#define XSETUP_TR_STUB_GetDefaultMaxBitrate(a)				XSTATUS_ERROR;	XDEBUG_ASSERT_ZERO("not supported")
#define XSETUP_TR_STUB_GetDefaultAverageBitrate(a)			XSTATUS_ERROR;	XDEBUG_ASSERT_ZERO("not supported")
#define XSETUP_TR_STUB_GetDiskSizeLimit(a)					XSTATUS_ERROR;	XDEBUG_ASSERT_ZERO("not supported")

#endif /* XTV_STUBS_XSETUP_TR_STUBS_ON */
#endif /* _XSETUP_TR_STUBS_H_ */



