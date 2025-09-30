/*****************************************************************************\
  Copyright (C) 2007  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Implementation details: This component is an implementation for campaign 
	data base so it will be called in shourt CDB (insted of ATM_MPL_CAT) 

  ===========================================================================
  VSS file:    $Workfile: $    $Revision: $
  VSS last change:    $Author: $    $Date: $    $Modtime: $
  
\*****************************************************************************/

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include "nds/xstd.h"
#include "atm_debug.h" 

/* project include files */
#include "atmlib_mpl_report.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

ATM_DEFINE_LOGGING_ID

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*****************************************************************************/
/***********************		API functions	  	   ***********************/
/*****************************************************************************/

/*===========================================================================*/
SYSTEM_STATUS ATMLIB_MPL_REPORT_Init(void)
{
    ATM_DEBUG_DEFINE_FUNC(ATMLIB_MPL_REPORT_Init)
    ATM_LOG_LOW_REPORT_0("start");
    return ATMLIB_MPL_REPORT_STATUS_OK;
}

/*===========================================================================*/
SYSTEM_STATUS ATMLIB_MPL_REPORT_Term(void)
{
    ATM_DEBUG_DEFINE_FUNC(ATMLIB_MPL_REPORT_Term)
    ATM_LOG_LOW_REPORT_0("start");
    return ATMLIB_MPL_REPORT_STATUS_OK;
}

/*===========================================================================*/
SYSTEM_STATUS ATMLIB_MPL_REPORT_NotifyAssetState(const ATMLIB_MPL_REPORT_ASSET_INFO* asset_info)
{
    ATM_DEBUG_DEFINE_FUNC(ATMLIB_MPL_REPORT_NotifyAssetState)
    ATM_LOG_LOW_REPORT_0("start");
    return ATMLIB_MPL_REPORT_STATUS_OK;
}


/*===========================================================================*/
SYSTEM_STATUS ATMLIB_MPL_REPORT_SessionEvent(const ATMLIB_MPL_REPORT_SESSION_EVENT_INFO* sessionReport)
{
    ATM_DEBUG_DEFINE_FUNC(ATMLIB_MPL_REPORT_SessionEvent)
    ATM_LOG_LOW_REPORT_0("start");
    return ATMLIB_MPL_REPORT_STATUS_OK;
}

