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
#ifndef _XUTIL_DISK_TR_STUBS_H_
#define _XUTIL_DISK_TR_STUBS_H_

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
#include "xutil_disk.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*===========================================================================*/
PUBFUNC XSTATUS XUTIL_DISK_TR_STUB_ComputeApproxSizeByBitrate(XDURATION duration,
															  XULONG max_bitrate, 
															  XULONG ave_bitrate,
															  XULONG* size _out_);

/*===========================================================================*/
PUBFUNC XSTATUS XUTIL_DISK_TR_STUB_ComputeApproxDurationByBitrate (XULONG size,
																   XULONG max_bitrate, 
																   XULONG ave_bitrate, 
																   XDURATION *duration _out_);

/*===========================================================================*/
PUBFUNC XSTATUS XUTIL_TR_STUB_DriveSizeInKB (_in_ XCHAR *drvString,
											 _out_ XULONG *size);

/*===========================================================================*/
PUBFUNC XSTATUS XUTIL_TR_STUB_DriveFreeSizeInKB (_in_ XCHAR *drvString, 
												 _out_ XULONG *size);

/*===========================================================================*/
PUBFUNC XSTATUS XUTIL_TR_STUB_DriveUsedSizeInKB (_in_ XCHAR *drvString, 
												 _out_ XULONG *size);

#endif /* _XUTIL_DISK_TR_STUBS_H_ */



