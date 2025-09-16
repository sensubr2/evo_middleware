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
#ifndef _XT_T048_CI_STUBS_H_
#define _XT_T048_CI_STUBS_H_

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
#include "xt_t048.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/* NOTE!!! The APIs should not be used. Instead of APIs the MW stubs library should be used */

/*===========================================================================*/
PUBFUNC void XT_T048_COMMON_IMPL_AlarmInit();

/*===========================================================================*/
PUBFUNC XSTATUS XMW_ALARM_COMMON_IMPL_Set(_in_ const XDURATION time_offset,
	_in_ MW_ALARM_CALLBACK   pCb_function, _out_ MW_ALARM_TAG *pAlarm_tag);

/*===========================================================================*/
PUBFUNC XSTATUS XMW_ALARM_COMMON_IMPL_Cancel(_in_ MW_ALARM_TAG alarm_tag);

/*===========================================================================*/
PUBFUNC XSTATUS XMW_ALARM_COMMON_IMPL_Query(_in_  MW_ALARM_TAG alarm_tag,
	_out_ XDURATION *remaining_time, _out_ MW_ALARM_CALLBACK *ppCb_function);

/*===========================================================================*/
PUBFUNC XSTATUS XMW_TIME_COMMON_IMPL_ConvertToLocal(XTIME utc_time,
													XTIME* pLocal_time);

#endif /* _XT_T048_CI_STUBS_H_ */



