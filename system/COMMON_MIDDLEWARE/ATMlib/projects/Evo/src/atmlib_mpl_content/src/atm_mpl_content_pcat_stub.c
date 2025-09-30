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
#include "systemlocator.h"
#include "atmlib_mpl_content.h"
#include "content_pcat.h"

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
SYSTEM_STATUS ATMLIB_MPL_CONTENT_PCAT_Init(void)
{
    ATM_DEBUG_DEFINE_FUNC(ATMLIB_MPL_CONTENT_PCAT_Init)
    ATM_LOG_LOW_REPORT_0("Start");
    return ATMLIB_MPL_CONTENT_STATUS_OK;
}
/*===========================================================================*/
SYSTEM_STATUS ATMLIB_MPL_CONTENT_PCAT_Term(void)
{
    ATM_DEBUG_DEFINE_FUNC(ATMLIB_MPL_CONTENT_PCAT_Term)
    ATM_LOG_LOW_REPORT_0("Start");
    return ATMLIB_MPL_CONTENT_STATUS_OK;
}

/*===========================================================================*/
SYSTEM_STATUS ATMLIB_MPL_CONTENT_SyncStart(void)
{
    ATM_DEBUG_DEFINE_FUNC(ATMLIB_MPL_CONTENT_SyncStart)
    ATM_LOG_LOW_REPORT_0("Start");
    return ATMLIB_MPL_CONTENT_STATUS_OK;
}

/*===========================================================================*/
SYSTEM_STATUS ATMLIB_MPL_CONTENT_SyncGetStoredContent(ATMLIB_CONTENT_ASSET_INFO * asset_info)
{
    ATM_DEBUG_DEFINE_FUNC(ATMLIB_MPL_CONTENT_SyncGetStoredContent)
    ATM_LOG_LOW_REPORT_0("Start");
    return ATMLIB_MPL_CONTENT_STATUS_END_OF_LIST;
}

/*===========================================================================*/
SYSTEM_STATUS ATMLIB_MPL_CONTENT_GetAdInfoByInstanceID(uint32_t     instance_id,
                                                       AD_CONTENT_INFO  *pAdInfo)
{
    ATM_DEBUG_DEFINE_FUNC(ATMLIB_MPL_CONTENT_GetAdInfoByInstanceID)
    ATM_LOG_LOW_REPORT_0("Start");
    return ATMLIB_MPL_CONTENT_STATUS_NOT_FOUND;
}

/*===========================================================================*/
SYSTEM_STATUS ATMLIB_MPL_CONTENT_DeleteAsset(uint32_t instance_id)
{
    ATM_DEBUG_DEFINE_FUNC(ATMLIB_MPL_CONTENT_DeleteAsset)
    ATM_LOG_LOW_REPORT_0("Start");
    return ATMLIB_MPL_CONTENT_STATUS_NOT_FOUND;
}

SYSTEM_STATUS ATMLIB_MPL_CONTENT_XCATALOG_Lock(void)
{

    ATM_DEBUG_DEFINE_FUNC(ATMLIB_MPL_CONTENT_XCATALOG_Lock)
    ATM_LOG_LOW_REPORT_0("Start");
    return ATMLIB_MPL_CONTENT_STATUS_OK;

}
SYSTEM_STATUS ATMLIB_MPL_CONTENT_XCATALOG_UnLock(void)
{
    ATM_DEBUG_DEFINE_FUNC(ATMLIB_MPL_CONTENT_XCATALOG_UnLock)
    ATM_LOG_LOW_REPORT_0("Start");

    return ATMLIB_MPL_CONTENT_STATUS_OK;
}

