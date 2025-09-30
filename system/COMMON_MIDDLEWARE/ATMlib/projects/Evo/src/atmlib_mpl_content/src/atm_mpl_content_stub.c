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
#include "string.h"
#include "atm_debug.h"
#include "atm_common.h"

/* project include files */
#include "atmlib_mpl_content.h"
#include "systemconfig.h"
#include "content_pcat.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
/*Max number of assets allowed per session.
Note: In fusion this value is set to 1500,Need to discuss and finalize the value for Astro*/
#define DEFAULT_MAX_ASSET_ACQUISITION   100U

static uint32_t    num_of_assets; /*num of assets in array*/

ATM_DEFINE_LOGGING_ID

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*****************************************************************************/
/***********************		API functions	  	   ***********************/
/*****************************************************************************/

/*===========================================================================*/
SYSTEM_STATUS ATMLIB_MPL_CONTENT_Init(MEMMAN_API_MemoryPoolHandle *pMemPool)
{
    ATM_DEBUG_DEFINE_FUNC(ATMLIB_MPL_CONTENT_Init)
    ATM_LOG_LOW_REPORT_0("Start");
    return ATMLIB_MPL_CONTENT_STATUS_OK;
}

/*===========================================================================*/
SYSTEM_STATUS ATMLIB_MPL_CONTENT_Term(void)
{
    ATM_DEBUG_DEFINE_FUNC(ATMLIB_MPL_CONTENT_Term)
    ATM_LOG_LOW_REPORT_0("Start");
    return ATMLIB_MPL_CONTENT_STATUS_OK;
}

/*===========================================================================*/
SYSTEM_STATUS ATMLIB_MPL_CONTENT_PvrState(ATM_MPL_CONTENT_NOTIFY_READY notify_func)
{
    ATM_DEBUG_DEFINE_FUNC(ATMLIB_MPL_CONTENT_PvrState)
    SYSTEM_STATUS   status  = ATMLIB_MPL_CONTENT_STATUS_OK;
    ATM_LOG_FN_ENTRY();

    ATM_LOG_LOW_REPORT_0("Send MPL content ready notification to atmlib");
    notify_func();
    ATM_LOG_LOW_REPORT_0("Successfully sent MPL content ready notification");

    ATM_LOG_FN_EXIT(status);
    return status;
}

/*===========================================================================*/
SYSTEM_STATUS ATMLIB_MPL_CONTENT_EnableAssetAcquisition(ATMLIB_MPL_CONTENT_NOTIFY_ASSET_ACQUISITION_ENABLED notify_func_enabled,
                                                        ATMLIB_MPL_CONTENT_NOTIFY_ASSET_STATE               notify_func_asset_state)
{
    ATM_DEBUG_DEFINE_FUNC(ATMLIB_MPL_CONTENT_EnableAssetAcquisition)
    SYSTEM_STATUS   status  = ATMLIB_MPL_CONTENT_STATUS_OK;
    ATM_LOG_FN_ENTRY();

    ATM_LOG_LOW_REPORT_0("Send ASSET_ACQUISITION_ENABLED Notification");
    notify_func_enabled();
    ATM_LOG_LOW_REPORT_0("Successfully sent ASSET_ACQUISITION_ENABLED Notification");

    ATM_LOG_FN_EXIT(status);
    return status;
}

/*===========================================================================*/
SYSTEM_STATUS ATMLIB_MPL_CONTENT_DisableAssetAcquisition(void)
{
    ATM_DEBUG_DEFINE_FUNC(ATMLIB_MPL_CONTENT_DisableAssetAcquisition)
    ATM_LOG_LOW_REPORT_0("Start");
    return ATMLIB_MPL_CONTENT_STATUS_OK;
}

/*===========================================================================*/
SYSTEM_STATUS ATMLIB_MPL_CONTENT_StartSession(ATMLIB_MPL_CONTENT_SESSION_HANDLE * session_handle, ATMLIB_ASSET_ACQUISITION_TYPE acquisition_type)
{
    ATM_DEBUG_DEFINE_FUNC(ATMLIB_MPL_CONTENT_StartSession)
    ATM_LOG_LOW_REPORT_0("Start");
    return ATMLIB_MPL_CONTENT_STATUS_OK;
}

/*===========================================================================*/
SYSTEM_STATUS ATMLIB_MPL_CONTENT_EndSession(ATMLIB_MPL_CONTENT_SESSION_HANDLE session_handle)
{
    ATM_DEBUG_DEFINE_FUNC(ATMLIB_MPL_CONTENT_EndSession)
    ATM_LOG_LOW_REPORT_0("Start");
    return ATMLIB_MPL_CONTENT_STATUS_OK;
}

/*===========================================================================*/
SYSTEM_STATUS ATMLIB_MPL_CONTENT_CancelSession(ATMLIB_MPL_CONTENT_SESSION_HANDLE session_handle)
{
    ATM_DEBUG_DEFINE_FUNC(ATMLIB_MPL_CONTENT_CancelSession)
    ATM_LOG_LOW_REPORT_0("Start");
    return ATMLIB_MPL_CONTENT_STATUS_OK;
}
/*===========================================================================*/
SYSTEM_STATUS ATMLIB_MPL_CONTENT_AssetRequest(ATMLIB_MPL_CONTENT_SESSION_HANDLE session_handle,
                                              uint32_t instance_id)
{
    ATM_DEBUG_DEFINE_FUNC(ATMLIB_MPL_CONTENT_AssetRequest)
    ATM_LOG_LOW_REPORT_0("Start");

    num_of_assets++;
    ATM_LOG_LOW_REPORT_1("Number of assets requested = %d", num_of_assets);

    return ATMLIB_MPL_CONTENT_STATUS_OK;
}

/*===========================================================================*/
SYSTEM_STATUS ATMLIB_MPL_CONTENT_CancelAssetRequest(ATMLIB_MPL_CONTENT_SESSION_HANDLE session_handle,
                                                    uint32_t instance_id)
{
    ATM_DEBUG_DEFINE_FUNC(ATMLIB_MPL_CONTENT_CancelAssetRequest)
    ATM_LOG_LOW_REPORT_0("Start");
    return ATMLIB_MPL_CONTENT_STATUS_OK;
}
/*===========================================================================*/
SYSTEM_STATUS ATMLIB_MPL_CONTENT_IsSessionFull(ATMLIB_MPL_CONTENT_SESSION_HANDLE session_handle, uint32_t *pOutMaxAssetsAllowed, bool *pIsFull)
{
    ATM_DEBUG_DEFINE_FUNC(ATMLIB_MPL_CONTENT_IsSessionFull)
    SYSTEM_STATUS status = ATMLIB_MPL_CONTENT_STATUS_OK;

    *pOutMaxAssetsAllowed = DEFAULT_MAX_ASSET_ACQUISITION;
    if(num_of_assets >= DEFAULT_MAX_ASSET_ACQUISITION)
    {
        *pIsFull = true;
        ATM_LOG_LOW_REPORT_1("Asset acquisition array for session_handle [%d] is full", session_handle);
    }

    ATM_LOG_LOW_REPORT_1("Max Assets allowed = %d", *pOutMaxAssetsAllowed);

    return ATMLIB_MPL_CONTENT_STATUS_OK;
}

/*===========================================================================*/
SYSTEM_STATUS ATMLIB_MPL_CONTENT_GetMaxAssetsAllowed(uint32_t *pOutMaxAssetsAllowed)
{
    ATM_DEBUG_DEFINE_FUNC(ATMLIB_MPL_CONTENT_GetMaxAssetsAllowed)
    ATM_LOG_LOW_REPORT_0("Start");

    *pOutMaxAssetsAllowed = DEFAULT_MAX_ASSET_ACQUISITION;
    ATM_LOG_LOW_REPORT_1("Max Assets allowed = %d", *pOutMaxAssetsAllowed);

    return ATMLIB_MPL_CONTENT_STATUS_OK;
}
